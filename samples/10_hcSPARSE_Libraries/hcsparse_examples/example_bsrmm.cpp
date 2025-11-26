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
     *  C = alpha * A * op(B) + beta * C
     *
     *      |   1   0   2   -3  0   0   |
     *  A = |   0   4   0   0   1   1   |
     *      |   5   0   6   7   0   0   |
     *      |   0   0   1   0   0   0   |4x6
     *
     * block dim = 2
     *  dir = HCSPARSE_DIRECTION_COLUMN
     *  A_bsr_rows = |   0   3   5   |
     *  A_bsr_cols = |   0   1   2   0   1   |
     *  A_bsr_vals = |   1   0   0   4
     *                   2   0  -3   0
     *                   0   1   0   1
     *                   5   0   0   0
     *                   6   1   7   0   |
     *
     *      |   1   0   -1  |
     *  B = |   0   0   -2  |
     *      |   1   0   2   |
     *      |   -1  2   1   |
     *      |   1   0   1   |
     *      |   1   3   0   |6x3
     *
     *      |   0   0   0   |
     *  C = |   1   1   1   |
     *      |   0.5 0.5 0.5 |
     *      |   -1  -1  -1  |4x3
     *
     *  alpha = 0.5
     *  beta  = 2.0
     *
     *  Exact solution:
     *      |   3   -3  0   |
     *  C = |   3   3.5 -1.5|
     *      |   3   8   8   |
     *      |  -1.5 -2  -1  |4x3
     */

    // step 1: construct or read sparse matrix from file
    const int m = 4;
    const int k = 6;
    const int n = 3;
    const float alpha = 0.5f;
    const float beta = 2.0f;
    // bsr sparse matrix A, row and column index base is 0
    hcsparseDirection_t dir = HCSPARSE_DIRECTION_COLUMN;
    const int block_size = 2;
    const int mb = (m + block_size - 1) / block_size;
    const int kb = (k + block_size - 1) / block_size;
    const int nnzb = 5;
    std::vector<int> bsr_rows = {0, 3, 5};
    std::vector<int> bsr_cols = {0, 1, 2, 0, 1};
    std::vector<float> bsr_vals = {1, 0, 0, 4, 2, 0, -3, 0, 0, 1, 0, 1, 5, 0, 0, 0, 6, 1, 7, 0};

    // step 2: set input and golden data
    // column major dense matrix B(6x3) and C(4x3)
    std::vector<float> C_res(m * n, 0);
    int ldb = 6;
    int ldc = 4;
    std::vector<float> B = {1, 0, 1, -1, 1, 1, 0, 0, 0, 2, 0, 3, -1, -2, 2, 1, 1, 0};
    std::vector<float> C_init = {0, 1, 0.5, -1, 0, 1, 0.5, -1, 0, 1, 0.5, -1};
    std::vector<float> C_golden = {3, 3, 3, -1.5, -3, 3.5, 8, -2, 0, -1.5, 8, -1};

    // step 3: allocate and initialize device memory
    int *d_bsr_rows = nullptr;
    int *d_bsr_cols = nullptr;
    float *d_bsr_vals = nullptr;
    float *d_B = nullptr;
    float *d_C = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_bsr_rows), (mb + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_bsr_cols), nnzb * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_bsr_vals), nnzb * block_size * block_size * sizeof(float)));

    HPCC_CHECK(hcMalloc((void **)&d_B, B.size() * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&d_C, C_res.size() * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_bsr_rows, bsr_rows.data(), (mb + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_bsr_cols, bsr_cols.data(), nnzb * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(
        hcMemcpy(d_bsr_vals, bsr_vals.data(), nnzb * block_size * block_size * sizeof(float), hcMemcpyHostToDevice));

    HPCC_CHECK(hcMemcpy(d_B, B.data(), B.size() * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_C, C_init.data(), C_res.size() * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseMatDescr_t desc_matA;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(desc_matA)));
    HCSP_CHECK(hcsparseSetMatType(desc_matA, HCSPARSE_MATRIX_TYPE_GENERAL));
    HCSP_CHECK(hcsparseSetMatIndexBase(desc_matA, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseSbsrmm(handle, dir, HCSPARSE_OPERATION_NON_TRANSPOSE, HCSPARSE_OPERATION_NON_TRANSPOSE, mb, n,
                              kb, nnzb, &alpha, desc_matA, d_bsr_vals, d_bsr_rows, d_bsr_cols, block_size, d_B, ldb,
                              &beta, d_C, ldc));
    hcDeviceSynchronize();

    // step 5: check results
    HPCC_CHECK(hcMemcpy(C_res.data(), d_C, m * n * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(C_golden, C_res);
    printf("Relative error of hcsparse bsr spmm example is: %le\n", eps);

    HCSP_CHECK(hcsparseDestroyMatDescr(desc_matA));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(d_bsr_rows));
    HPCC_CHECK(hcFree(d_bsr_cols));
    HPCC_CHECK(hcFree(d_bsr_vals));
    HPCC_CHECK(hcFree(d_B));
    HPCC_CHECK(hcFree(d_C));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
