export HPCC_PATH=/opt/hpcc
export LD_LIBRARY_PATH=${HPCC_PATH}/lib:${HPCC_PATH}/ompi/lib:${LD_LIBRARY_PATH}

NETCARD=mlx5_0
CASE_NAME=${HPCC_PATH}/samples/hccl_tests/ib_perf/tests/ib_write_bw

if [ -n "$1" ]; then
    NETCARD="$1"
fi

${CASE_NAME} -d ${NETCARD} --use_hpcc=0
