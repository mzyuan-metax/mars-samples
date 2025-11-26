export HPCC_PATH=/opt/hpcc
export HPCC_CLANG_PATH=/opt/hpcc/htgpu_llvm/bin/
export LD_LIBRARY_PATH=/opt/hpcc/htgpu_llvm/lib:/opt/hpcc/ompi/lib/:/opt/hpcc/lib:${LD_LIBRARY_PATH}
export PATH=/usr/local/bin:/usr/bin:/usr/local/sbin:/usr/sbin:/opt/maca/bin:/opt/hpcc/htgpu_llvm/bin:/opt/hpcc/ompi/bin:/opt/hpcc/tools/cu-bridge/tools:/opt/hpcc/tools/cu-bridge/bin:/usr/local/cuda/bin:${LD_LIBRARY_PATH}