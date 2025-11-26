#!/bin/bash
export HPCC_PATH=/opt/hpcc
BENCH_NAME=${HPCC_PATH}/samples/hccl_tests/benchmark/TransferBenchHpcc
HOST_NAME=10.2.179.61:1,10.2.179.62:1,10.2.179.63:1,10.2.179.64:1,10.2.179.65:1,10.2.179.66:1,10.2.179.67:1,10.2.179.68:1
IP_MASK=10.2.179.0/24
IB_PORT=mlx5_0,mlx5_1
RANKS=8

IB_EXE_NAME=ib_write_bw
IB_EXE_PATH=${HPCC_PATH}/samples/hccl_tests/ib_perf/tests
IB_TEST_MODE=0
if [[ "$1" == "all" ]]; then
    IB_TEST_MODE=1
fi

LIB_PATH_ENV="-x LD_LIBRARY_PATH=${HPCC_PATH}/lib:${HPCC_PATH}/ompi/lib"
IB_ENV="-x IB_PORT=${IB_PORT} -x IB_EXE_PATH=${IB_EXE_PATH} -x IB_EXE_NAME=${IB_EXE_NAME} -x IB_TEST_MODE=${IB_TEST_MODE} -x HOST_NAME=${HOST_NAME}"
MPI_RUN_OPT="-mca btl_tcp_if_include ${IP_MASK} -mca pml ^ucx -mca osc ^ucx -mca btl ^openib"

${HPCC_PATH}/ompi/bin/mpirun -n ${RANKS} -host ${HOST_NAME} ${MPI_RUN_OPT} ${LIB_PATH_ENV} ${IB_ENV} ${BENCH_NAME} ib