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
     *     |  1    2    0   0  |       |  3 6  |       | 1  2 |
     * A  =|  3    4    5   0  |, B  = | 12 24 |, X  = | 1  2 |
     *     |  0    6    7   8  |       | 21 42 |       | 1  2 |
     *     |  0    0    9  10  |       | 19 38 |       | 1  2 |
     *
     * Exact solution:
     *
     *   X = | 1, 1, 1, 1, 2, 2, 2, 2 |
     */

    // step 1: construct or read matrix from file
    const int m = 4;
    const int ldb = 4;
    const int n = 2;

    std::vector<float> dl = {0, 3, 6, 9};
    std::vector<float> d = {1, 4, 7, 10};
    std::vector<float> du = {2, 5, 8, 0};
    std::vector<float> B = {3, 12, 21, 19, 6, 24, 42, 38};
    std::vector<float> h_X = {0, 0, 0, 0, 0, 0, 0, 0};

    // step 2: set golden data
    std::vector<float> golden_h_X = {1, 1, 1, 1, 2, 2, 2, 2};

    // step 3: allocate and initialize device memory
    float* d_dl = nullptr;
    float* d_d = nullptr;
    float* d_du = nullptr;
    float* d_X = nullptr;

    HPCC_CHECK(hcMalloc((void**)&d_dl, sizeof(float) * m));
    HPCC_CHECK(hcMalloc((void**)&d_d, sizeof(float) * m));
    HPCC_CHECK(hcMalloc((void**)&d_du, sizeof(float) * m));
    HPCC_CHECK(hcMalloc((void**)&d_X, sizeof(float) * ldb * n));

    HPCC_CHECK(hcMemcpy(d_dl, dl.data(), sizeof(float) * m, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_d, d.data(), sizeof(float) * m, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_du, du.data(), sizeof(float) * m, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_X, B.data(), sizeof(float) * ldb * n, hcMemcpyHostToDevice));

    // step 4: prepare workspace
    size_t bufferSize;
    void* d_buffer;
    hcsparseHandle_t hcsparseHandle = nullptr;
    HCSP_CHECK(hcsparseCreate(&hcsparseHandle));
    HCSP_CHECK(hcsparseSgtsv2_nopivot_bufferSizeExt(hcsparseHandle, m, n, d_dl, d_d, d_du, d_X, ldb, &bufferSize))

    HPCC_CHECK(hcMalloc((void**)&d_buffer, bufferSize))

    // step 5: solve A * X = B
    HCSP_CHECK(hcsparseSgtsv2_nopivot(hcsparseHandle, m, n, d_dl, d_d, d_du, d_X, ldb, d_buffer))
    HPCC_CHECK(hcMemcpy(h_X.data(), d_X, ldb * n * sizeof(float), hcMemcpyDeviceToHost));

    // step 6: print and check results
    float eps = RelativeError(h_X, golden_h_X);
    printf("Relative error of hcsparse no pivot gtsv example is: %le\n", eps);

    // step 7: release device resources
    HCSP_CHECK(hcsparseDestroy(hcsparseHandle));
    HPCC_CHECK(hcFree(d_dl));
    HPCC_CHECK(hcFree(d_d));
    HPCC_CHECK(hcFree(d_du));
    HPCC_CHECK(hcFree(d_X));
    HPCC_CHECK(hcFree(d_buffer));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
