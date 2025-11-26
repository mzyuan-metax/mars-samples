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
     *  C = alpha * AB + beta * C：
     *      |   1   0   2   -3  0   0   |
     *  A = |   0   4   0   0   1   1   |
     *      |   5   0   6   7   0   0   |
     *      |   0   0   1   0   0   0   |4x6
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
    // row major csr sparse matrix A, row and column index base is 0
    const int nnz = 10;
    std::vector<int> csr_rows = {0, 3, 6, 9, 10};
    std::vector<int> csr_cols = {0, 2, 3, 1, 4, 5, 0, 2, 3, 2};
    std::vector<float> csr_vals = {1, 2, -3, 4, 1, 1, 5, 6, 7, 1};

    // step 2: set input and golden data
    // column major dense matrix B(6x3) and C(4x3)
    std::vector<float> C_res(m * n, 0);
    int ldb = 3;
    int ldc = 4;
    std::vector<float> B = {1, 0, -1, 0, 0, -2, 1, 0, 2, -1, 2, 1, 1, 0, 1, 1, 3, 0};
    std::vector<float> C_init = {0, 1, 0.5, -1, 0, 1, 0.5, -1, 0, 1, 0.5, -1};
    std::vector<float> C_golden = {3, 3, 3, -1.5, -3, 3.5, 8, -2, 0, -1.5, 8, -1};

    // step 3: allocate and initialize device memory
    int *d_csr_rows = nullptr;
    int *d_csr_cols = nullptr;
    float *d_csr_vals = nullptr;
    float *d_B = nullptr;
    float *d_C = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_csr_rows), (m + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_cols), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_vals), nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc(&d_B, B.size() * sizeof(float)));
    HPCC_CHECK(hcMalloc(&d_C, C_res.size() * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_csr_rows, csr_rows.data(), (m + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_cols, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_vals, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B, B.data(), B.size() * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_C, C_init.data(), C_res.size() * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseSpMatDescr_t desc_matA;
    hcsparseDnMatDescr_t desc_matB;
    hcsparseDnMatDescr_t desc_matC;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateCsr(&desc_matA, m, k, nnz, d_csr_rows, d_csr_cols, d_csr_vals, HCSPARSE_INDEX_32I,
                                 HCSPARSE_INDEX_32I, HCSPARSE_INDEX_BASE_ZERO, HPCC_R_32F));
    HCSP_CHECK(hcsparseCreateDnMat(&desc_matB, n, k, ldb, d_B, HPCC_R_32F, HCSPARSE_ORDER_COL));
    HCSP_CHECK(hcsparseCreateDnMat(&desc_matC, m, n, ldc, d_C, HPCC_R_32F, HCSPARSE_ORDER_COL));
    size_t hcsp_buffersize;
    HCSP_CHECK(hcsparseSpMM_bufferSize(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, HCSPARSE_OPERATION_TRANSPOSE, &alpha,
                                       desc_matA, desc_matB, &beta, desc_matC, HPCC_R_32F, HCSPARSE_SPMM_ALG_DEFAULT,
                                       &hcsp_buffersize));
    void *hpcc_buffer;
    hcsp_buffersize = std::max(hcsp_buffersize, MIN_BUFFER_SIZE);
    HPCC_CHECK(hcMalloc(&hpcc_buffer, hcsp_buffersize));
    HCSP_CHECK(hcsparseSpMM_preprocess(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, HCSPARSE_OPERATION_TRANSPOSE, &alpha,
                                       desc_matA, desc_matB, &beta, desc_matC, HPCC_R_32F, HCSPARSE_SPMM_ALG_DEFAULT,
                                       hpcc_buffer));
    HCSP_CHECK(hcsparseSpMM(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, HCSPARSE_OPERATION_TRANSPOSE, &alpha, desc_matA,
                            desc_matB, &beta, desc_matC, HPCC_R_32F, HCSPARSE_SPMM_ALG_DEFAULT, hpcc_buffer));
    hcDeviceSynchronize();

    // step 5: check results
    HPCC_CHECK(hcMemcpy(C_res.data(), d_C, m * n * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(C_golden, C_res);
    printf("Relative error of hcsparse csr spmm example is: %le\n", eps);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroySpMat(desc_matA));
    HCSP_CHECK(hcsparseDestroyDnMat(desc_matB));
    HCSP_CHECK(hcsparseDestroyDnMat(desc_matC));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(hpcc_buffer));
    HPCC_CHECK(hcFree(d_csr_rows));
    HPCC_CHECK(hcFree(d_csr_cols));
    HPCC_CHECK(hcFree(d_csr_vals));
    HPCC_CHECK(hcFree(d_B));
    HPCC_CHECK(hcFree(d_C));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
