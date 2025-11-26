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

SHELL=/bin/bash
HPCC_PATH?=/opt/hpcc
IDIR?=-I$(HPCC_PATH)/include
LDIR?=-L$(HPCC_PATH)/lib
TARGET_FPROP?=conv_fprop
HTCC?=$(HPCC_PATH)/htgpu_llvm/bin/htcc
HTCCFLAGS?=-x hpcc
ARCHFLAGS?=-offload-arch native
all: $(TARGET_FPROP)

$(TARGET_FPROP):
	$(HTCC) $(HTCCFLAGS) $(ARCHFLAGS) --hpcc-path=$(HPCC_PATH) conv_fprop_example.cpp example_utils.cpp \
	   $(IDIR) $(LDIR) -lhcdnn -o $(TARGET_FPROP)

run: $(TARGET_FPROP)
	source env_setup.sh && $(shell find ./ -name $(TARGET_FPROP))

clean:
	rm -f $(TARGET_FPROP)
