/* Copyright © 2023 Mars Integrated Circuits (Shanghai) Co.,Ltd. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification, are
 * permitted provided that the following conditions are met:
 *  1. Redistributions of source code must retain the above copyright notice, this list of
 *     conditions and the following disclaimer.
 *  2. Redistributions in binary form must reproduce the above copyright notice, this list of
 *     conditions and the following disclaimer in the documentation and/or other materials
 *     provided with the distribution.
 *  3. Neither the name of the copyright holder nor the names of its contributors may be used
 *     to endorse or promote products derived from this software without specific prior written
 *     permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef EXAMPLE_CONV_FPROP_EXAMPLE_UTILS_H_  // NOLINT
#define EXAMPLE_CONV_FPROP_EXAMPLE_UTILS_H_  // NOLINT
#include <stdint.h>
#include <string.h>

#include "hcdnn/hcdnn.h"

const double kEps = 1e-5;

#define CHECK_CALL(f)                                                                              \
    {                                                                                              \
        hcdnnStatus_t err = static_cast<hcdnnStatus_t>(f);                                         \
        if (err != HCDNN_STATUS_SUCCESS) {                                                         \
            std::cout << "  Error occurred: " << err << std::endl;                                 \
            std::exit(1);                                                                          \
        }                                                                                          \
    }

void FwdConvCpu(float *dst,
                const float *src,
                const float *fil,
                uint32_t bs,
                uint32_t fu,
                uint32_t fv,
                uint32_t inx,
                uint32_t iny,
                uint32_t inc,
                uint32_t onx,
                uint32_t ony,
                uint32_t onc);

bool Check(const float *a, const float *b, uint32_t n, double eps = kEps, uint32_t skip = 0);

void PaddingCPU(float *dst,
                const float *src,
                const uint32_t dst_elements,
                int *pad,
                uint32_t h,
                uint32_t w,
                uint32_t batch,
                uint32_t in_channel);

void StripArgs(char *s);

bool FindArg(int argc, char *argv[], char *arg);
void DelArg(int argc, char **argv, int index);
int FindIntArg(int argc, char **argv, const char *arg, int def);
float FindFloatArg(int argc, char **argv, const char *arg, float def);

#endif  // NOLINT
