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
     *     |  1    8   13   0  |       | 1 |       | -0.0592 |
     * A1 =|  5    2    9  14  |, b1 = | 2 |, x1 = |  0.3428 |
     *     | 11    6    3  10  |       | 3 |       | -0.1295 |
     *     |  0   12    7   4  |       | 4 |       |  0.1982 |
     *
     *     | 15   22   27   0  |       | 5 |       | -0.0012 |
     * A2 =| 19   16   23  28  |, b2 = | 6 |, x2 = |  0.2792 |
     *     | 25   20   17  24  |       | 7 |       | -0.0416 |
     *     |  0   26   21  18  |       | 8 |       |  0.0898 |
     *
     * Exact solution:
     *
     *   X = | -0.059152, -0.001203, 0.342773, 0.279155,
     *         -0.129464, -0.041607, 0.198242, 0.089761 |
     */

    // step 1: construct or read matrix from file
    const int m = 4;
    const int batch_count = 2;
    // Penta-diagonal matrix A1 and matrix A2
    std::vector<float> ds = {0, 0, 0, 0, 11, 25, 12, 26};

    std::vector<float> dl = {0, 0, 5, 19, 6, 20, 7, 21};

    std::vector<float> d = {1, 15, 2, 16, 3, 17, 4, 18};

    std::vector<float> du = {8, 22, 9, 23, 10, 24, 0, 0};

    std::vector<float> dw = {13, 27, 14, 28, 0, 0, 0, 0};

    std::vector<float> B = {1, 5, 2, 6, 3, 7, 4, 8};

    std::vector<float> h_X = {0, 0, 0, 0, 0, 0, 0, 0};

    // step 2: set golden data
    std::vector<float> golden_h_X = {-0.059152, -0.001203, 0.342773, 0.279155,
                                     -0.129464, -0.041607, 0.198242, 0.089761};

    // step 3: allocate and initialize device memory
    float* d_ds = nullptr;
    float* d_dl = nullptr;
    float* d_d = nullptr;
    float* d_du = nullptr;
    float* d_dw = nullptr;
    float* d_X = nullptr;

    HPCC_CHECK(hcMalloc((void**)&d_ds, sizeof(float) * m * batch_count));
    HPCC_CHECK(hcMalloc((void**)&d_dl, sizeof(float) * m * batch_count));
    HPCC_CHECK(hcMalloc((void**)&d_d, sizeof(float) * m * batch_count));
    HPCC_CHECK(hcMalloc((void**)&d_du, sizeof(float) * m * batch_count));
    HPCC_CHECK(hcMalloc((void**)&d_dw, sizeof(float) * m * batch_count));
    HPCC_CHECK(hcMalloc((void**)&d_X, sizeof(float) * m * batch_count));

    HPCC_CHECK(hcMemcpy(d_ds, ds.data(), sizeof(float) * m * batch_count, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_dl, dl.data(), sizeof(float) * m * batch_count, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_d, d.data(), sizeof(float) * m * batch_count, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_du, du.data(), sizeof(float) * m * batch_count, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_dw, dw.data(), sizeof(float) * m * batch_count, hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_X, B.data(), sizeof(float) * m * batch_count, hcMemcpyHostToDevice));

    // step 4: prepare workspace
    size_t bufferSize;
    void* d_buffer;
    int algo = 0;
    hcsparseHandle_t hcsparseHandle = nullptr;
    HCSP_CHECK(hcsparseCreate(&hcsparseHandle));
    HCSP_CHECK(hcsparseSgpsvInterleavedBatch_bufferSizeExt(hcsparseHandle, algo, m, d_ds, d_dl, d_d, d_du, d_dw, d_X,
                                                           batch_count, &bufferSize))

    HPCC_CHECK(hcMalloc((void**)&d_buffer, bufferSize))

    // step 5: solve Aj*xj = bj
    HCSP_CHECK(
        hcsparseSgpsvInterleavedBatch(hcsparseHandle, algo, m, d_ds, d_dl, d_d, d_du, d_dw, d_X, batch_count, d_buffer))
    HPCC_CHECK(hcMemcpy(h_X.data(), d_X, m * batch_count * sizeof(float), hcMemcpyDeviceToHost));

    // step 6: print and check results
    for (int b = 0; b < batch_count; ++b) {
        printf("Batch #%d:", b);
        for (int i = 0; i < m; ++i) {
            printf(" %f", h_X[batch_count * i + b]);
        }
        printf("\n");
    }
    float eps = RelativeError(h_X, golden_h_X);
    printf("Relative error of hcsparse batched gpsv example is: %le\n", eps);

    // step 7: release device resources
    HCSP_CHECK(hcsparseDestroy(hcsparseHandle));
    HPCC_CHECK(hcFree(d_ds));
    HPCC_CHECK(hcFree(d_dl));
    HPCC_CHECK(hcFree(d_d));
    HPCC_CHECK(hcFree(d_du));
    HPCC_CHECK(hcFree(d_dw));
    HPCC_CHECK(hcFree(d_X));
    HPCC_CHECK(hcFree(d_buffer));

    if (eps > 1e-5) {
        return -1;
    }

    return 0;
}
