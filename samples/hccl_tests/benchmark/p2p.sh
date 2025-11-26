#!/bin/bash
export HPCC_PATH=/opt/hpcc

export LD_LIBRARY_PATH=$HPCC_PATH/lib:${HPCC_PATH}/ompi/lib
export P2P_MODE=1
#export NUM_CPU_DEVICES=0

#Enable CPU cache for ARM, X86 enable CPU cache by default
export GTT_CPU_CACHE_ENABLED=1

BENCH_NAME=${HPCC_PATH}/samples/hccl_tests/benchmark/TransferBenchHpcc
${BENCH_NAME} p2p
