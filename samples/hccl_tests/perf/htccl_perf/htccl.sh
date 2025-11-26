#!/bin/bash

export HPCC_PATH=/opt/hpcc
export LD_LIBRARY_PATH=${HPCC_PATH}/lib:${HPCC_PATH}/ompi/lib
export FORCE_ACTIVE_WAIT=1

GPU_NUM=4
VERSION=21605   #plugin version
LOG_LEVE=error

HTCCL_ENV="-x NCCL_FORCE_USE_MN_MIX=1 -x HCCL_EXT_CCL_ENABLE=1 -x HCCL_HC_PLUGIN=${HPCC_PATH}/lib/libhtccl_${VERSION}plugin.so"
BENCH_NAME=${HPCC_PATH}/samples/hccl_tests/perf/htccl_perf/all_reduce_perf
DEBUG_INFO="-x NCCL_DEBUG=${LOG_LEVE} -x HCCL_DEBUG=${LOG_LEVE}"
COMM_SET="-x NCCL_BUFFSIZE=8388608 -x NCCL_ALGO=Ring -x NCCL_PROTO=Simple -x  NCCL_LIMIT_RING_LL_THREADTHRESHOLDS=2 -x NCCL_P2P_LEVEL=SYS"

if [[ $1 -gt 0 && $1 -lt 65 ]]; then
  GPU_NUM=$1
fi
MPI_PROCESS_NUM=${GPU_NUM}
${HPCC_PATH}/ompi/bin/mpirun -np ${MPI_PROCESS_NUM} --allow-run-as-root -mca pml ^ucx ${HTCCL_ENV} ${DEBUG_INFO} ${COMM_SET} ${BENCH_NAME} -b 1K -e 1024M -f 2 -g 1 -n 10
