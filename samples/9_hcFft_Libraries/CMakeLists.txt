################################################################################
# Copyright © 2023 Mars Integrated Circuits (Shanghai) Co.,Ltd. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without modification, are
# permitted provided that the following conditions are met:
#   1. Redistributions of source code must retain the above copyright notice, this list of
#      conditions and the following disclaimer.
#   2. Redistributions in binary form must reproduce the above copyright notice, this list of
#      conditions and the following disclaimer in the documentation and/or other materials
#      provided with the distribution.
#   3. Neither the name of the copyright holder nor the names of its contributors may be used
#      to endorse or promote products derived from this software without specific prior written
#      permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
# A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
# OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
# EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
# PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
# PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
# OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
# (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#

CMAKE_MINIMUM_REQUIRED(VERSION 3.16)
project(examples)

set(HPCC_PATH "/opt/hpcc")
set(HPCC_CLANG_PATH "${HPCC_PATH}/htgpu_llvm/bin")
set(ISU_FASTMODEL "1")

INCLUDE_DIRECTORIES(${HPCC_CLANG_PATH}/../lib)
INCLUDE_DIRECTORIES(${HPCC_PATH}/include/)
INCLUDE_DIRECTORIES(${HPCC_PATH}/include/hcfft/)
INCLUDE_DIRECTORIES(${HPCC_PATH}/include/hcr/)
INCLUDE_DIRECTORIES(${HPCC_PATH}/include/common/)
LINK_DIRECTORIES(${HPCC_PATH}/lib)
set( sample_list
   complex_1d
   complex_2d
   complex_3d
   real2complex_1d
   real2complex_2d
   real2complex_3d
   )

foreach( sample ${sample_list} )
	add_executable(hcfft_${sample} ${sample}.cpp)
	target_link_libraries(hcfft_${sample} hcfft hcruntime)
endforeach()
