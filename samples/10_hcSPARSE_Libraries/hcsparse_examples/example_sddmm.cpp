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


#include <hc_runtime.h>

#include <vector>

#include "example_utils.hpp"
#include "hcsparse.h"

int main() {
    /*
     *  C = alpha * A^T * B & C + beta * C:
     *
     *      |  1  3  5 -1 |
     *  A = |  0  4 -6 -1 |
     *      |  2 -4  6  1 |
     *      | -3 -5  7  1 |
     *      | -2  1 -7  1 |5x4
     *
     *        |   1   0   2  -3  -2 |
     *  A^T = |   3   4  -4  -5   1 |
     *        |   5  -6   6   7  -7 |
     *        |  -1  -1   1   1   1 |4x5
     *
     *      |   1   1  -1   |
     *  B = |   0   1  -2   |
     *      |   1  -1   2   |
     *      |  -1   2   1   |
     *      |   1   3   2   |5x3
     *
     *      |   0   1   0  |
     *  C = |   1   0   1  |
     *      | 0.5 0.5   0  |
     *      |  -1   0  -1  |4x3
     *
     *  alpha = 0.5
     *  beta  = 2.0
     *
     *  Exact solution:
     *      |    0  -4.5    0  |
     *  C = |  4.5     0   -9  |
     *      | -0.5    -6    0  |
     *      |   -2     0    2  |4x3
     */

    // step 1: construct or read sparse matrix from file
    const int m = 4;
    const int k = 5;
    const int n = 3;
    const float alpha = 0.5f;
    const float beta = 2.0f;
    const int nnz = 7;
    int lda = 4;
    int ldb = 3;
    std::vector<float> A = {1, 3, 5, -1, 0, 4, -6, -1, 2, -4, 6, 1, -3, -5, 7, 1, -2, 1, -7, 1};
    std::vector<float> B = {1, 1, -1, 0, 1, -2, 1, -1, 2, -1, 2, 1, 1, 3, 2};
    std::vector<int> C_csr_rows = {0, 1, 3, 5, 7};
    std::vector<int> C_csr_cols = {1, 0, 2, 0, 1, 0, 2};
    std::vector<float> C_csr_vals = {1, 1, 1, 0.5, 0.5, -1, -1};
    // step 2: set input and golden data
    std::vector<float> C_csr_vals_golden = {-4.5, 4.5, -9, -0.5, -6, -2, 2};

    // step 3: allocate and initialize device memory
    int *d_csr_rows = nullptr;
    int *d_csr_cols = nullptr;
    float *d_csr_vals = nullptr;
    float *d_A = nullptr;
    float *d_B = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_csr_rows), (m + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_cols), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_vals), nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_A), A.size() * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_B), B.size() * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_csr_rows, C_csr_rows.data(), (m + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_cols, C_csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_vals, C_csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_A, A.data(), A.size() * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B, B.data(), B.size() * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseSpMatDescr_t desc_matC;
    hcsparseDnMatDescr_t desc_matA;
    hcsparseDnMatDescr_t desc_matB;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateDnMat(&desc_matA, m, k, lda, d_A, HPCC_R_32F, HCSPARSE_ORDER_COL));
    HCSP_CHECK(hcsparseCreateDnMat(&desc_matB, n, k, ldb, d_B, HPCC_R_32F, HCSPARSE_ORDER_COL));
    HCSP_CHECK(hcsparseCreateCsr(&desc_matC, m, n, nnz, d_csr_rows, d_csr_cols, d_csr_vals, HCSPARSE_INDEX_32I,
                                 HCSPARSE_INDEX_32I, HCSPARSE_INDEX_BASE_ZERO, HPCC_R_32F));
    size_t hcsp_buffersize;
    HCSP_CHECK(hcsparseSDDMM_bufferSize(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, HCSPARSE_OPERATION_TRANSPOSE, &alpha,
                                        desc_matA, desc_matB, &beta, desc_matC, HPCC_R_32F, HCSPARSE_SDDMM_ALG_DEFAULT,
                                        &hcsp_buffersize));
    void *hpcc_buffer;
    HPCC_CHECK(hcMalloc(&hpcc_buffer, hcsp_buffersize));
    HCSP_CHECK(hcsparseSDDMM_preprocess(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, HCSPARSE_OPERATION_TRANSPOSE, &alpha,
                                        desc_matA, desc_matB, &beta, desc_matC, HPCC_R_32F, HCSPARSE_SDDMM_ALG_DEFAULT,
                                        hpcc_buffer));
    HCSP_CHECK(hcsparseSDDMM(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, HCSPARSE_OPERATION_TRANSPOSE, &alpha, desc_matA,
                             desc_matB, &beta, desc_matC, HPCC_R_32F, HCSPARSE_SDDMM_ALG_DEFAULT, hpcc_buffer));
    hcDeviceSynchronize();

    // step 5: check results
    HPCC_CHECK(hcMemcpy(C_csr_vals.data(), d_csr_vals, nnz * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(C_csr_vals_golden, C_csr_vals);
    printf("Relative error of hcsparse sddmm example is: %le\n", eps);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroySpMat(desc_matC));
    HCSP_CHECK(hcsparseDestroyDnMat(desc_matA));
    HCSP_CHECK(hcsparseDestroyDnMat(desc_matB));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(hpcc_buffer));
    HPCC_CHECK(hcFree(d_csr_rows));
    HPCC_CHECK(hcFree(d_csr_cols));
    HPCC_CHECK(hcFree(d_csr_vals));
    HPCC_CHECK(hcFree(d_A));
    HPCC_CHECK(hcFree(d_B));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
