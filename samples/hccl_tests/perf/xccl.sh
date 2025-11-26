TEST_LIB=/opt/hpcc/lib

TEST_DIR=/opt/hpcc/samples/hccl_tests/htccl_perf/
#BENCH_NAMES="all_reduce_perf all_gather_perf reduce_scatter_perf sendrecv_perf scatter_perf reduce_scatter_perf alltoall_perf broadcast_perf"
BENCH_NAMES="all_reduce_perf"

HOST_IP=10.21.61.25:8,10.21.61.26:8
IP_MASK=10.21.61.0/24
GPU_NUM=16
VERSION=21605
IB_PORT=mlx5_0,mlx5_1
LOG_LEVEL=error

if [[ -z "$1" || -z "$2" || -z "$3" || -z "$4" ]]; then
  echo "Use the default ip addr. Run with parameters for custom ip addr, for example: bash xccl.sh ip_1 ip_2 ip_mask gpu_num"
else
  HOST_IP=$1,$2
  IP_MASK=$3
  GPU_NUM=$4
fi

MPI_RUN_OPT="--allow-run-as-root -mca btl_tcp_if_include ${IP_MASK} -mca pml ^ucx -mca osc ^ucx -mca btl ^openib"
HTCCL_ENABLE="-x HCCL_EXT_CCL_ENABLE=1 -x  HCCL_HC_PLUGIN=/opt/hpcc/lib/libhtccl_${VERSION}plugin.so"
DEBUG_ENV="-x NCCL_DEBUG=${LOG_LEVEL} -x NCCL_DEBUG_SUBSYS=INIT -x HCCL_DEBUG=${LOG_LEVEL} -x HCCL_DEBUG_SUBSYS=INIT"
NET_ENV="-x NCCL_IB_DISABLE=0 -x NCCL_SOCKET_IFNAME=ens,bond"
IB_HCA_ENV="-x NCCL_IB_HCA=${IB_PORT}"
COMMON_ENV="-x NCCL_BUFFSIZE=8388608 -x NCCL_ALGO=Ring -x NCCL_PROTO=Simple -x NCCL_LIMIT_RING_LL_THREADTHRESHOLDS=1 -x NCCL_P2P_LEVEL=SYS -x NCCL_NET_GDR_LEVEL=7 -x NCCL_CROSS_NIC=1"
UMD_ENV=" -x FORCE_ACTIVE_WAIT=1"

MPI_PROCESS_NUM=${GPU_NUM}
for BENCH in ${BENCH_NAMES}; do
  echo "${TEST_DIR}/${BENCH}"
  /opt/hpcc/ompi/bin/mpirun -n ${MPI_PROCESS_NUM} -host ${HOST_IP} ${MPI_RUN_OPT} ${HTCCL_ENABLE} ${UMD_ENV} ${COMMON_ENV} ${IB_HCA_ENV} ${DEBUG_ENV} ${NET_ENV} -x LD_LIBRARY_PATH=${TEST_LIB}:${MPI_HOME}/lib ${TEST_DIR}/${BENCH} -b 1K -e 1G -g 1 -n 10
done
