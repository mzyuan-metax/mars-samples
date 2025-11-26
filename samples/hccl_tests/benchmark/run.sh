#!/bin/bash
source ./topo.sh
HPCC_PATH=/opt/hpcc
HOST_NAME=10.2.179.61,10.2.179.62,10.2.179.63,10.2.179.64,10.2.179.65,10.2.179.66,10.2.179.67,10.2.179.68
#set min bandwidth:no connect, marslink x16, marslink x8, pcie switch, cross pcie switch
P2P_THRESHOLD_BANDWIDTH=0,45,22,47,10
A2A_THRESHOLD_BANDWIDTH=0,44,21,47,10
#Use bitmpi to set use node, Use all nodes by default(set nothing), eg:
#Set "1011" to use the first, third, and fourth nodes in 4nodes topo
#Set "10100010" to the first, third, and seventh nodes in 8nodes topo
USE_NODE=""
TEST_MODE="p2p"

#parse ip
if [ -n "$1" ]; then
    HOST_NAME=$1
fi
if [ -n "$2" ] && [ "$2" = "a2a" ]; then
    TEST_MODE="a2a"
fi
IP_LIST=$HOST_NAME
IFS=',' read -ra IPS <<< "$IP_LIST"

HOST_ARG=""
IP_END=""
IP_MASK=""
for IP in "${IPS[@]}"; do
    if [ -n "$HOST_ARG" ]; then
        HOST_ARG+=","
    fi
    IP_END=$IP
    HOST_ARG+="${IP}:1"
done
IP_MASK="$(echo "$IP_END" | cut -d. -f1-3).0/24"
RANKS=${#IPS[@]}

#get topo
search_dir="/sys/class/htcd/htcd/layout/nodes"
TOPO_TYPE=0
TOPO_BIT_MAP=""
MEM_FLAG=""
TOPO_TYPES=$(grep -rE 'topology_id[[:space:]]+[0-9]+' "$search_dir" | awk '{print $2}')
GPUS_PER_NODE=$(echo "$TOPO_TYPES" | wc -l)
GPU_NUM=$((RANKS * GPUS_PER_NODE))
UNIQUE_TOPO_TYPES=$(echo "$TOPO_TYPES" | sort -u | wc -l)

if [ "$UNIQUE_TOPO_TYPES" -eq 1 ]; then
    TOPO_TYPE=$(echo "$TOPO_TYPES" | head -n1)
else
    echo "topo识别失败,各GPU topo信息不一致"
    exit 1
fi
if [[ $TOPO_TYPE = "11" ]]; then
    TOPO_BIT_MAP=$(remove_all_whitespace_bash "$DF32_TOPO")
    MEM_FLAG=0
elif [ "$TOPO_TYPE" = "10" ] || { [ "$TOPO_TYPE" = "8" ] && [ "$RANKS" -gt 2 ]; }; then
    TOPO_BIT_MAP=$(remove_all_whitespace_bash "$DRAGONFLY_SWITCHBOX_TOPO")
    MEM_FLAG=5
elif  [[ $TOPO_TYPE = "8" ]]; then
    TOPO_BIT_MAP=$(remove_all_whitespace_bash "$DRAGONFLY16_TOPO")
elif  [[ $TOPO_TYPE = "7" ]]; then
    echo "机器未training!"
    exit 1
else
    echo "topo识别失败 topo type=$TOPO_TYPE"
    exit 1
fi

BENCH_NAME=${HPCC_PATH}/samples/hccl_tests/benchmark/TransferBenchHpcc
LIB_PATH_ENV="-x LD_LIBRARY_PATH=${HPCC_PATH}/lib:${HPCC_PATH}/ompi/lib"
MPI_RUN_OPT="-mca btl_tcp_if_include ${IP_MASK} -mca pml ^ucx -mca osc ^ucx -mca btl ^openib"

COMMON_ENV="-x HTLOG_LEVEL=error -x DATA_CHECK=1 -x RESULT_CHECK=1 -x DEBUG_LOG=0 -x NUM_GPU_DEVICES=${GPU_NUM} -x NUM_CPU_DEVICES=0 -x USE_SINGLE_STREAM=0 -x TOPO_BIT_MAP=${TOPO_BIT_MAP} -x SET_MEM_FLAG=${MEM_FLAG} -x ENABLE_DRAGONFLY=5 -x USE_NODE=${USE_NODE} -x OUTPUT_JSON=${OUTPUT_JSON}"
P2P_ENV="-x HPCC_DIRECT_DISPATCH=1 -x P2P_MODE=1 -x USE_GPU_DMA=0 -x THRESHOLD_BANDWIDTH=${P2P_THRESHOLD_BANDWIDTH}"
A2A_ENV="-x A2A_DIRECT=1 -x THRESHOLD_BANDWIDTH=${A2A_THRESHOLD_BANDWIDTH}"

if [[ $TEST_MODE = "p2p" ]]; then
    ${HPCC_PATH}/ompi/bin/mpirun -n ${RANKS} -host ${HOST_ARG} ${MPI_RUN_OPT} ${COMMON_ENV} ${P2P_ENV} ${LIB_PATH_ENV} ${BENCH_NAME} p2p
elif  [[ $TEST_MODE = "a2a" ]]; then
    ${HPCC_PATH}/ompi/bin/mpirun -n ${RANKS} -host ${HOST_ARG} ${MPI_RUN_OPT} ${COMMON_ENV} ${A2A_ENV} ${LIB_PATH_ENV} ${BENCH_NAME} a2a 1G
fi
