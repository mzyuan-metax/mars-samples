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


#include <hcr/hc_runtime.h>

#include <vector>

#include "example_utils.hpp"
#include "hcsparse.h"

int main() {
    /*
     *      |  8    2    0   0  |        |  6 |
     * A1 = |  5   12    6   0  |, b1  = |  5 |
     *      |  0    4    7   1  |        | 14 |
     *      |  0    0    2   6  |        | 28 |
     *
     *      |  3   -1    0   0  |        |  2 |
     * A2 = |  1    7    3   0  |, b2  = | 21 |
     *      |  0    4   11   1  |        |-20 |
     *      |  0    0   -2   5  |        | -9 |
     *
     * Exact solution:
     *
     *   X = | 1, -1, 2, 4,
     *         2, 4, -3, -3 |
     */

    // step 1: construct or read column-major Tridiagonal matrices from file
    const int m = 4;
    const int batch_count = 2;
    const int batch_stride = m;

    std::vector<float> dl = {0, 5, 4, 2, 0, 1, 4, -2};

    std::vector<float> d = {8, 12, 7, 6, 3, 7, 11, 5};

    std::vector<float> du = {2, 6, 1, 0, -1, 3, 1, 0};

    std::vector<float> B = {6, 5, 14, 28, 2, 21, -20, -9};

    std::vector<float> h_X = {0, 0, 0, 0, 0, 0, 0, 0};

    // step 2: set golden data
    std::vector<float> golden_h_X = {1, -1, 2, 4, 2, 4, -3, -3};

    // step 3: allocate and initialize device memory
    float* d_dl = nullptr;
    float* d_d = nullptr;
    float* d_du = nullptr;
    float* d_X = nullptr;

    HPCC_CHECK(hcMalloc((void**)&d_dl, sizeof(float) * batch_count * batch_stride));
    HPCC_CHECK(hcMalloc((void**)&d_d, sizeof(float) * batch_count * batch_stride));
    HPCC_CHECK(hcMalloc((void**)&d_du, sizeof(float) * batch_count * batch_stride));
    HPCC_CHECK(hcMalloc((void**)&d_X, sizeof(float) * batch_count * batch_stride));

    HPCC_CHECK(hcMemcpy(d_dl, dl.data(), sizeof(float) * batch_count * batch_stride, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_d, d.data(), sizeof(float) * batch_count * batch_stride, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_du, du.data(), sizeof(float) * batch_count * batch_stride, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_X, B.data(), sizeof(float) * batch_count * batch_stride, hcMemcpyHostToDevice));

    // step 4: determine and allocate buffer needed for the calculation
    size_t bufferSize;
    void* d_buffer;
    hcsparseHandle_t hcsparseHandle = nullptr;
    HCSP_CHECK(hcsparseCreate(&(hcsparseHandle)));
    HCSP_CHECK(hcsparseSgtsv2StridedBatch_bufferSizeExt(hcsparseHandle, m, d_dl, d_d, d_du, d_X, batch_count,
                                                        batch_stride, &bufferSize))

    HPCC_CHECK(hcMalloc((void**)&d_buffer, bufferSize))

    // step 5: solve tridiagonal systems Aj*xj = bj
    HCSP_CHECK(hcsparseSgtsv2StridedBatch(hcsparseHandle, m, d_dl, d_d, d_du, d_X, batch_count, batch_stride, d_buffer))
    HPCC_CHECK(hcMemcpy(h_X.data(), d_X, batch_count * batch_stride * sizeof(float), hcMemcpyDeviceToHost));

    // step 6: print and check results
    for (int b = 0; b < batch_count; ++b) {
        printf("Batch #%d:", b);
        for (int i = 0; i < m; ++i) {
            printf(" %f", h_X[batch_stride * b + i]);
        }
        printf("\n");
    }
    float eps = RelativeError(h_X, golden_h_X);
    printf("Relative error of hcsparse gtsv2StridedBatch example is: %le\n", eps);

    // step 7: release device resources
    HCSP_CHECK(hcsparseDestroy(hcsparseHandle));
    HPCC_CHECK(hcFree(d_dl));
    HPCC_CHECK(hcFree(d_d));
    HPCC_CHECK(hcFree(d_du));
    HPCC_CHECK(hcFree(d_X));
    HPCC_CHECK(hcFree(d_buffer));

    if (eps > 1e-5) {
        return -1;
    }

    return 0;
}
