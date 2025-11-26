#!/bin/bash
source ./topo.sh
HPCC_PATH=/opt/hpcc

TOPO_MODE=3

if [[ -z "$1" ]]; then
  echo "Use the default topo mode, value is ${TOPO_MODE}."
else
  TOPO_MODE=$1
fi

if [[ ${TOPO_MODE} = "5" ]]; then
  HOST_NAME=10.193.78.113:1,10.193.78.114:1,10.193.78.115:1,10.193.78.116:1
  IP_MASK=10.193.78.0/24
  GPU_NUM=32
  RANKS=4
  MEM_FLAG=0
  TOPO_BIT_MAP=$(remove_all_whitespace_bash "$DF32_TOPO")
elif [[ ${TOPO_MODE} = "4" ]]; then
  HOST_NAME=10.2.179.61:1,10.2.179.62:1,10.2.179.63:1,10.2.179.64:1,10.2.179.65:1,10.2.179.66:1,10.2.179.67:1,10.2.179.68:1
  IP_MASK=10.2.179.0/24
  GPU_NUM=64
  RANKS=8
  MEM_FLAG=5
elif [[ ${TOPO_MODE} = "3" ]]; then
  HOST_NAME=10.2.179.61:1,10.2.179.62:1,10.2.179.63:1,10.2.179.64:1
  IP_MASK=10.2.179.0/24
  GPU_NUM=32
  RANKS=4
  MEM_FLAG=5
elif [[ ${TOPO_MODE} = "2" ]]; then #OAM pcie switch box
  HOST_NAME=10.2.179.61:1,10.2.179.62:1
  IP_MASK=10.2.179.0/24
  GPU_NUM=16
  RANKS=2
else #dragonfly16
  HOST_NAME=10.2.179.61:1,10.2.179.62:1
  IP_MASK=10.2.179.0/24
  GPU_NUM=16
  RANKS=2
fi

BENCH_NAME=${HPCC_PATH}/samples/hccl_tests/benchmark/TransferBenchHpcc
LIB_PATH_ENV="-x LD_LIBRARY_PATH=${HPCC_PATH}/lib:${HPCC_PATH}/ompi/lib"
MPI_RUN_OPT="-mca btl_tcp_if_include ${IP_MASK} -mca pml ^ucx -mca osc ^ucx -mca btl ^openib"

A2A_TEST=OFF
COMMON_ENV="-x HTLOG_LEVEL=error -x ENHANCED_LOG=0 -x DATA_CHECK=1 -x DEBUG_LOG=0 -x LATENCY_LOG=0 -x NUM_GPU_DEVICES=${GPU_NUM} -x NUM_CPU_DEVICES=0 -x ENABLE_DRAGONFLY=${TOPO_MODE} -x SET_MEM_FLAG=${MEM_FLAG}"
P2P_ENV="-x HPCC_DIRECT_DISPATCH=1 -x P2P_MODE=1 -x ENABLE_ONE2ALL=0 -x DISABLE_ELETRIC=0 -x DISABLE_PCI=0 -x DISABLE_LIGHT=0 -x USE_SINGLE_STREAM=1 -x TOPO_BIT_MAP=${TOPO_BIT_MAP}"
A2A_ENV="-x DISABLE_ELETRIC=0 -x DISABLE_PCI=1 -x DISABLE_LIGHT=0 -x DISABLE_SAME_BOX=1"

if [[ ${A2A_TEST} = "ON" ]]; then
  ${HPCC_PATH}/ompi/bin/mpirun -n ${RANKS} -host ${HOST_NAME} ${MPI_RUN_OPT} ${COMMON_ENV} ${A2A_ENV} ${LIB_PATH_ENV} ${BENCH_NAME} a2a 2G
else
  ${HPCC_PATH}/ompi/bin/mpirun -n ${RANKS} -host ${HOST_NAME} ${MPI_RUN_OPT} ${COMMON_ENV} ${P2P_ENV} ${LIB_PATH_ENV} ${BENCH_NAME} p2p
fi