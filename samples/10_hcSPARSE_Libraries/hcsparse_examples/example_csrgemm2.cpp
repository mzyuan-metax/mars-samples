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
     *  D = AB：
     *      |   1   0   2   -1  0   0   |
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
     *      |   0   1   0   |
     *  C = |   1   1   1   |
     *      |   0.5 0.5 0.5 |
     *      |   -1  -1  -1  |4x3
     *
     *  alpha = 1.0
     *  beta  = 2.0
     *
     *  Exact solution:
     *      |   4   0   2   |
     *  D = |   4   5   -5  |
     *      |   5   15  15  |
     *      |   -1  -2  0   |4x3
     */

    // step 1: construct or read sparse matrix from file
    const int m = 4;
    const int k = 6;
    const int n = 3;
    const float alpha = 1.0f;
    const float beta = 2.0f;
    // row major csr sparse matrix A, row and column index base is 0
    const int A_nnz = 10;
    std::vector<int> A_rows = {0, 3, 6, 9, 10};
    std::vector<int> A_cols = {0, 2, 3, 1, 4, 5, 0, 2, 3, 2};
    std::vector<float> A_vals = {1, 2, -1, 4, 1, 1, 5, 6, 7, 1};
    // row major csr sparse matrix B, row and column index base is 0
    const int B_nnz = 12;
    std::vector<int> B_rows = {0, 2, 3, 5, 8, 10, 12};
    std::vector<int> B_cols = {0, 2, 2, 0, 2, 0, 1, 2, 0, 2, 0, 1};
    std::vector<float> B_vals = {1, -1, -2, 1, 2, -1, 2, 1, 1, 1, 1, 3};
    // row major csr sparse matrix C, row and column index base is 0
    const int C_nnz = 10;
    std::vector<int> C_rows = {0, 1, 4, 7, 10};
    std::vector<int> C_cols = {1, 0, 1, 2, 0, 1, 2, 0, 1, 2};
    std::vector<float> C_vals = {1, 1, 1, 1, 0.5, 0.5, 0.5, -1, -1, -1};

    // step 2: set csr matrix D golden data
    std::vector<int> D_rows_golden = {0, 3, 6, 9, 12};
    std::vector<int> D_cols_golden = {0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2};
    std::vector<float> D_vals_golden = {4, 0, 2, 4, 5, -5, 5, 15, 15, -1, -2, 0};

    // step 3: allocate and initialize device memory
    int *d_A_rows = nullptr;
    int *d_A_cols = nullptr;
    float *d_A_vals = nullptr;
    int *d_B_rows = nullptr;
    int *d_B_cols = nullptr;
    float *d_B_vals = nullptr;
    int *d_C_rows = nullptr;
    int *d_C_cols = nullptr;
    float *d_C_vals = nullptr;
    int *d_D_rows = nullptr;
    int *d_D_cols = nullptr;
    float *d_D_vals = nullptr;
    HPCC_CHECK(hcMalloc((void **)(&d_A_rows), (m + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_A_cols), A_nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_A_vals), A_nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)(&d_B_rows), (k + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_B_cols), B_nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_B_vals), B_nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)(&d_C_rows), (m + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_C_cols), C_nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_C_vals), C_nnz * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_A_rows, A_rows.data(), (m + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_A_cols, A_cols.data(), A_nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_A_vals, A_vals.data(), A_nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B_rows, B_rows.data(), (k + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B_cols, B_cols.data(), B_nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B_vals, B_vals.data(), B_nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_C_rows, C_rows.data(), (m + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_C_cols, C_cols.data(), C_nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_C_vals, C_vals.data(), C_nnz * sizeof(float), hcMemcpyHostToDevice));

    // step 4: create handle and matrix descriptor
    hcsparseHandle_t handle;
    hcsparseMatDescr_t A_descr;
    hcsparseMatDescr_t B_descr;
    hcsparseMatDescr_t C_descr;
    hcsparseMatDescr_t D_descr;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(A_descr)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(B_descr)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(C_descr)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(D_descr)));
    HCSP_CHECK(hcsparseSetMatIndexBase(A_descr, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseSetMatIndexBase(B_descr, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseSetMatIndexBase(C_descr, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseSetMatIndexBase(D_descr, HCSPARSE_INDEX_BASE_ZERO));

    hcsparseCsrgemm2Info_t D_info;
    HCSP_CHECK(hcsparseCreateCsrgemm2Info(&D_info));

    // step 5: determine and allocate buffer needed for the calculation
    size_t buffer_size;
    HCSP_CHECK(hcsparseScsrgemm2_bufferSizeExt(handle, m, n, k, &alpha, A_descr, A_nnz, d_A_rows, d_A_cols, B_descr,
                                               B_nnz, d_B_rows, d_B_cols, &beta, C_descr, C_nnz, d_C_rows, d_C_cols,
                                               D_info, &buffer_size));
    void *buffer;
    HPCC_CHECK(hcMalloc(&buffer, buffer_size));

    // step 6: calculate and allocate nnz and csr row array of output matrix D
    int D_nnz;
    HPCC_CHECK(hcMalloc(&d_D_rows, (m + 1) * sizeof(int)));
    HCSP_CHECK(hcsparseXcsrgemm2Nnz(handle, m, n, k, A_descr, A_nnz, d_A_rows, d_A_cols, B_descr, B_nnz, d_B_rows,
                                    d_B_cols, C_descr, C_nnz, d_C_rows, d_C_cols, D_descr, d_D_rows, &D_nnz, D_info,
                                    buffer));
    HPCC_CHECK(hcMalloc(&d_D_cols, D_nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc(&d_D_vals, D_nnz * sizeof(float)));

    // step 7: calculate colomn and value array of output matrix D
    HCSP_CHECK(hcsparseScsrgemm2(handle, m, n, k, &alpha, A_descr, A_nnz, d_A_vals, d_A_rows, d_A_cols, B_descr, B_nnz,
                                 d_B_vals, d_B_rows, d_B_cols, &beta, C_descr, C_nnz, d_C_vals, d_C_rows, d_C_cols,
                                 D_descr, d_D_vals, d_D_rows, d_D_cols, D_info, buffer));

    // step 8: check results
    std::vector<int> D_rows(m + 1, 0);
    std::vector<int> D_cols(D_nnz, 0);
    std::vector<float> D_vals(D_nnz, 0);
    HPCC_CHECK(hcMemcpy(D_rows.data(), d_D_rows, (m + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(D_cols.data(), d_D_cols, D_nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(D_vals.data(), d_D_vals, D_nnz * sizeof(float), hcMemcpyDeviceToHost));

    int correct = 1;
    for (int i = 0; i < m + 1; i++) {
        if (D_rows[i] != D_rows_golden[i]) {
            correct = 0;
            break;
        }
    }
    for (int i = 0; i < D_nnz; i++) {
        if (D_cols[i] != D_cols_golden[i] || D_vals[i] != D_vals_golden[i]) {
            correct = 0;
            break;
        }
    }

    // step 9: release resources
    HCSP_CHECK(hcsparseDestroyCsrgemm2Info(D_info));
    HCSP_CHECK(hcsparseDestroyMatDescr(A_descr));
    HCSP_CHECK(hcsparseDestroyMatDescr(B_descr));
    HCSP_CHECK(hcsparseDestroyMatDescr(C_descr));
    HCSP_CHECK(hcsparseDestroyMatDescr(D_descr));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(d_A_rows));
    HPCC_CHECK(hcFree(d_A_cols));
    HPCC_CHECK(hcFree(d_A_vals));
    HPCC_CHECK(hcFree(d_B_rows));
    HPCC_CHECK(hcFree(d_B_cols));
    HPCC_CHECK(hcFree(d_B_vals));
    HPCC_CHECK(hcFree(d_C_rows));
    HPCC_CHECK(hcFree(d_C_cols));
    HPCC_CHECK(hcFree(d_C_vals));
    HPCC_CHECK(hcFree(d_D_rows));
    HPCC_CHECK(hcFree(d_D_cols));
    HPCC_CHECK(hcFree(d_D_vals));
    HPCC_CHECK(hcFree(buffer));

    if (correct)
        printf("csrgemm2_example test PASSED\n");
    else {
        printf("csrgemm2_example test FAILED: wrong result\n");
        return -1;
    }

    return 0;
}
