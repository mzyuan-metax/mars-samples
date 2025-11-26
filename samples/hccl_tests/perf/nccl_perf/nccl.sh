#!/bin/bash

export HPCC_PATH=/opt/hpcc
export LD_LIBRARY_PATH=${HPCC_PATH}/lib:${HPCC_PATH}/ompi/lib

export NCCL_P2P_LEVEL=SYS
export NCCL_DEBUG=INFO
export NCCL_LIMIT_RING_LL_THREADTHRESHOLDS=1

BENCH_NAME=${HPCC_PATH}/samples/hccl_tests/perf/htccl_perf/all_reduce_perf
GPU_NUM=4

if [[ $1 -gt 0 && $1 -lt 65 ]]; then
  GPU_NUM=$1
fi
MPI_PROCESS_NUM=${GPU_NUM}
${HPCC_PATH}/ompi/bin/mpirun -np ${MPI_PROCESS_NUM} --allow-run-as-root -mca pml ^ucx ${BENCH_NAME} -b 1K -e 1024M -f 2 -g 1 -n 10
