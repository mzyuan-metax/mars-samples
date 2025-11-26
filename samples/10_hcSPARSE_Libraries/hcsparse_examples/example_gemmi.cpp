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

#include <cstdint>
#include <vector>

#include "example_utils.hpp"
#include "hcsparse.h"

int main() {
    /*
     *  C = alpha * A * B_T + beta * C:
     *
     *  (A column major)
     *      |   1   2   3   4   5   |
     *      |   6   7   8   9   10  |
     *  A = |   -1  -2  -3  -4  -5  |
     *      |   1   1   1   1   1   |4x5
     *
     *  B(csr row major)
     *      |   0   2   0   0   0  |
     *  B = |   1   0   0   -1  1  |
     *      |   0   0   3   0   -2 |3x5
     *
     *      |   1   2   3   |
     *      |   4   5   6   |
     *  C = |   -1  -1  -1  |
     *      |   1   1   1   |4x3
     *
     *  alpha = 0.5
     *  beta  = 2.0
     *  Exact solution(column major):
     *      |   4   5     5.5  |
     *      |   15  13.5  14   |
     *  C = |   -4  -3    -1.5 |
     *      |   3   2.5   2.5  |4x3
     *
     */

    // step 1: set input and golden data
    const int m = 4;
    const int n = 3;
    const int k = 5;
    const int nnz = 6;
    const int lda = 4;
    const int ldc = 4;
    const float alpha = 0.5f;
    const float beta = 2.0f;
    std::vector<float> A = {1, 6, -1, 1, 2, 7, -2, 1, 3, 8, -3, 1, 4, 9, -4, 1, 5, 10, -5, 1};
    std::vector<float> C_init = {1, 4, -1, 1, 2, 5, -1, 1, 3, 6, -1, 1};
    std::vector<float> C_golden = {4, 15, -4, 3, 5, 13.5, -3, 2.5, 5.5, 14, -1.5, 2.5};
    std::vector<float> C_res(m * n, 0);
    // sparse matrix B in csr format
    std::vector<int> B_csc_rows = {1, 0, 3, 4, 2, 4};
    std::vector<int> B_csc_cols = {0, 1, 4, 6};
    std::vector<float> B_csc_vals = {2, 1, -1, 1, 3, -2};

    // step 2: allocate and initialize device memory
    int *d_B_csc_rows = nullptr;
    int *d_B_csc_cols = nullptr;
    float *d_B_csc_vals = nullptr;
    float *d_A = nullptr;
    float *d_C = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_B_csc_rows), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_B_csc_cols), (n + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_B_csc_vals), nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&d_A, A.size() * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&d_C, C_init.size() * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_B_csc_rows, B_csc_rows.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B_csc_cols, B_csc_cols.data(), (n + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B_csc_vals, B_csc_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_A, A.data(), A.size() * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_C, C_init.data(), C_init.size() * sizeof(float), hcMemcpyHostToDevice));

    // step 3: call kernel api
    hcsparseHandle_t handle = nullptr;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseSgemmi(handle, m, n, k, nnz, &alpha, d_A, lda, d_B_csc_vals, d_B_csc_cols, d_B_csc_rows, &beta,
                              d_C, ldc));

    // step 4: check results
    HPCC_CHECK(hcMemcpy(C_init.data(), d_C, m * n * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(C_golden, C_init);
    printf("Relative error of hcsparse gemmi example is: %le\n", eps);

    // step 5: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(d_B_csc_rows));
    HPCC_CHECK(hcFree(d_B_csc_cols));
    HPCC_CHECK(hcFree(d_B_csc_vals));
    HPCC_CHECK(hcFree(d_A));
    HPCC_CHECK(hcFree(d_C));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
