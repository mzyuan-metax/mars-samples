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
     *  C = alpha * A + beta * B：
     *      |   1   0   2   -3  0   0   |
     *  A = |   0   4   0   0   1   1   |
     *      |   5   0   6   7   0   0   |3x6
     *
     *      |   1   0   -1  1   0   1   |
     *  B = |   0   0   -2  1   3   0   |
     *      |   1   0   2   -1  1   2   |3x6
     *
     *  alpha = 0.5
     *  beta  = 2.0
     *
     *  Exact solution:
     *      |   2.5  0   -1   0.5   0    2    |
     *  C = |   0    2   -4   2     6.5  0.5  |
     *      |   4.5  0   7    1.5   2    4    |3x6
     */

    // step 1: construct or read sparse matrix from file
    const int m = 3;
    const int n = 6;
    const float alpha = 0.5f;
    const float beta = 2.0f;
    // row major csr sparse matrices A and B, row and column index base is 0
    const int A_nnz = 9;
    std::vector<int> A_rows = {0, 3, 6, 9};
    std::vector<int> A_cols = {0, 2, 3, 1, 4, 5, 0, 2, 3};
    std::vector<float> A_vals = {1, 2, -3, 4, 1, 1, 5, 6, 7};

    const int B_nnz = 12;
    std::vector<int> B_rows = {0, 4, 7, 12};
    std::vector<int> B_cols = {0, 2, 3, 5, 2, 3, 4, 0, 2, 3, 4, 5};
    std::vector<float> B_vals = {1, -1, 1, 1, -2, 1, 3, 1, 2, -1, 1, 2};

    // step 2: set csr matrix C golden data
    std::vector<int> C_rows_golden = {0, 4, 9, 14};
    std::vector<int> C_cols_golden = {0, 2, 3, 5, 1, 2, 3, 4, 5, 0, 2, 3, 4, 5};
    std::vector<float> C_vals_golden = {2.5, -1, 0.5, 2, 2, -4, 2, 6.5, 0.5, 4.5, 7, 1.5, 2, 4};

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
    HPCC_CHECK(hcMalloc((void **)(&d_A_rows), (m + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_A_cols), A_nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_A_vals), A_nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)(&d_B_rows), (m + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_B_cols), B_nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_B_vals), B_nnz * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_A_rows, A_rows.data(), (m + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_A_cols, A_cols.data(), A_nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_A_vals, A_vals.data(), A_nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B_rows, B_rows.data(), (m + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B_cols, B_cols.data(), B_nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_B_vals, B_vals.data(), B_nnz * sizeof(float), hcMemcpyHostToDevice));

    // step 4: create handle and matrix descriptor
    hcsparseHandle_t handle;
    hcsparseMatDescr_t hcsp_descr_A;
    hcsparseMatDescr_t hcsp_descr_B;
    hcsparseMatDescr_t hcsp_descr_C;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(hcsp_descr_A)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(hcsp_descr_B)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(hcsp_descr_C)));
    HCSP_CHECK(hcsparseSetMatIndexBase(hcsp_descr_A, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseSetMatIndexBase(hcsp_descr_B, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseSetMatIndexBase(hcsp_descr_C, HCSPARSE_INDEX_BASE_ZERO));
    hcsparseSetPointerMode(handle, HCSPARSE_POINTER_MODE_HOST);

    void *temp_buffer = nullptr;
    size_t buffer_size = 0;

    HCSP_CHECK(hcsparseScsrgeam2_bufferSizeExt(handle, m, n, &alpha, hcsp_descr_A, A_nnz, d_A_vals, d_A_rows, d_A_cols,
                                               &beta, hcsp_descr_B, B_nnz, d_B_vals, d_B_rows, d_B_cols, hcsp_descr_C,
                                               d_C_vals, d_C_rows, d_C_cols, &buffer_size));
    buffer_size = std::max(buffer_size, MIN_BUFFER_SIZE);
    HPCC_CHECK(hcMalloc((void **)&temp_buffer, buffer_size));

    // step 5: calculate and allocate nnz and csr row array of output matrix C
    int C_nnz;
    HPCC_CHECK(hcMalloc((void **)(&d_C_rows), (m + 1) * sizeof(int)));

    // step 6: calculate colomn and value array of output matrix C
    HCSP_CHECK(hcsparseXcsrgeam2Nnz(handle, m, n, hcsp_descr_A, A_nnz, d_A_rows, d_A_cols, hcsp_descr_B, B_nnz,
                                    d_B_rows, d_B_cols, hcsp_descr_C, d_C_rows, &C_nnz, temp_buffer));
    HPCC_CHECK(hcMalloc((void **)(&d_C_cols), C_nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)(&d_C_vals), C_nnz * sizeof(float)));

    HCSP_CHECK(hcsparseScsrgeam2(handle, m, n, &alpha, hcsp_descr_A, A_nnz, d_A_vals, d_A_rows, d_A_cols, &beta,
                                 hcsp_descr_B, B_nnz, d_B_vals, d_B_rows, d_B_cols, hcsp_descr_C, d_C_vals, d_C_rows,
                                 d_C_cols, temp_buffer));

    // step 7: check results
    std::vector<int> C_rows(m + 1, 0);
    std::vector<int> C_cols(C_nnz, 0);
    std::vector<float> C_vals(C_nnz, 0);
    HPCC_CHECK(hcMemcpy(C_rows.data(), d_C_rows, (m + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(C_cols.data(), d_C_cols, C_nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(C_vals.data(), d_C_vals, C_nnz * sizeof(float), hcMemcpyDeviceToHost));
    int correct = 1;
    for (int i = 0; i < m + 1; i++) {
        if (C_rows[i] != C_rows_golden[i]) {
            correct = 0;
            break;
        }
    }
    for (int i = 0; i < C_nnz; i++) {
        if (C_cols[i] != C_cols_golden[i] || C_vals[i] != C_vals_golden[i]) {
            correct = 0;
            break;
        }
    }

    // step 8: release resources
    HCSP_CHECK(hcsparseDestroyMatDescr(hcsp_descr_A));
    HCSP_CHECK(hcsparseDestroyMatDescr(hcsp_descr_B));
    HCSP_CHECK(hcsparseDestroyMatDescr(hcsp_descr_C));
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
    HPCC_CHECK(hcFree(temp_buffer));

    if (correct)
        printf("csrgeam_example test PASSED\n");
    else {
        printf("csrgeam_example test FAILED: wrong result\n");
        return -1;
    }

    return 0;
}
