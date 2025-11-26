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
     *      |   1   0   2   -3  0   |
     *      |   0   4   0   0   1   |
     *  A = |   5   0   6   7   0   |
     *      |   0   8   0   9   0   |

     *  Exact solution:
     *  csr_rows = |   0   3   5   8   10   |
     *  csr_cols = |   0   2   3   1   4   0   2   3   1   3   |
     *  csr_vals = |   1   2  -3   4   1   5   6   7   8   9   |
     *
     *  csc_rows = |   0   2   1   3   0   2   0   2   3   1   |
     *  csc_cols = |   0   2   4   6   9   10   |
     *  csc_vals = |   1   5   4   8   2   6   -3  7   9   1  |
     */

    // step 1: construct, read, or convert dense format to get input matrix
    int m = 4;
    int n = 5;
    int lda = 4;
    int nnz = 0;
    std::vector<float> dense_matrix = {1, 0, 5, 0, 0, 4, 0, 8, 2, 0, 6, 0, -3, 0, 7, 9, 0, 1, 0, 0};
    // row major csr sparse matrix, row and column index base is 0
    std::vector<int> csr_rows;
    std::vector<int> csr_cols;
    std::vector<float> csr_vals;
    // column major csc sparse matrix, row and column index base is 0
    std::vector<int> csc_rows;
    std::vector<int> csc_cols;
    std::vector<float> csc_vals;

    // step 2: set golden data
    int nnz_golden = 10;

    std::vector<int> csr_rows_golden = {0, 3, 5, 8, 10};
    std::vector<int> csr_cols_golden = {0, 2, 3, 1, 4, 0, 2, 3, 1, 3};
    std::vector<float> csr_vals_golden = {1, 2, -3, 4, 1, 5, 6, 7, 8, 9};

    std::vector<int> csc_rows_golden = {0, 2, 1, 3, 0, 2, 0, 2, 3, 1};
    std::vector<int> csc_cols_golden = {0, 2, 4, 6, 9, 10};
    std::vector<float> csc_vals_golden = {1, 5, 4, 8, 2, 6, -3, 7, 9, 1};

    // step 3: allocate and initialize device memory
    // dense matrix in device
    float *dense_matrix_device = nullptr;
    HPCC_CHECK(hcMalloc((void **)&dense_matrix_device, lda * n * sizeof(float)));
    HPCC_CHECK(hcMemcpy(dense_matrix_device, dense_matrix.data(), lda * n * sizeof(*dense_matrix_device),
                        hcMemcpyHostToDevice));
    // csr list in device
    float *csr_vals_device = nullptr;
    int *csr_rows_device = nullptr;
    int *csr_cols_device = nullptr;
    int *nnz_per_row_device = nullptr;
    HPCC_CHECK(hcMalloc((void **)&nnz_per_row_device, m * sizeof(int)));
    // csc list in device
    float *csc_vals_device = nullptr;
    int *csc_rows_device = nullptr;
    int *csc_cols_device = nullptr;
    int *nnz_per_column_device = nullptr;
    HPCC_CHECK(hcMalloc((void **)&nnz_per_column_device, n * sizeof(int)));

    // step 4: call kernel api
    hcsparseDirection_t dir = HCSPARSE_DIRECTION_ROW;
    hcsparseHandle_t handle = nullptr;
    hcsparseMatDescr_t hcsp_descr_A;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(hcsp_descr_A)));
    HCSP_CHECK(hcsparseSetMatIndexBase(hcsp_descr_A, HCSPARSE_INDEX_BASE_ZERO));
    // to CSR
    HCSP_CHECK(hcsparseSnnz(handle, dir, m, n, hcsp_descr_A, dense_matrix_device, lda, nnz_per_row_device, &nnz));
    HPCC_CHECK(hcMalloc((void **)&csr_rows_device, (m + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_cols_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_vals_device, nnz * sizeof(float)));
    HCSP_CHECK(hcsparseSdense2csr(handle, m, n, hcsp_descr_A, dense_matrix_device, lda, nnz_per_row_device,
                                  csr_vals_device, csr_rows_device, csr_cols_device));
    csr_rows.resize(m + 1);
    csr_cols.resize(nnz);
    csr_vals.resize(nnz);
    HPCC_CHECK(hcMemcpy(csr_rows.data(), csr_rows_device, (m + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csr_cols.data(), csr_cols_device, nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csr_vals.data(), csr_vals_device, nnz * sizeof(float), hcMemcpyDeviceToHost));
    // to CSC
    dir = HCSPARSE_DIRECTION_COLUMN;
    HCSP_CHECK(hcsparseSnnz(handle, dir, m, n, hcsp_descr_A, dense_matrix_device, lda, nnz_per_column_device, &nnz));
    HPCC_CHECK(hcMalloc((void **)&csc_rows_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csc_cols_device, (n + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csc_vals_device, nnz * sizeof(float)));
    HCSP_CHECK(hcsparseSdense2csc(handle, m, n, hcsp_descr_A, dense_matrix_device, lda, nnz_per_column_device,
                                  csc_vals_device, csc_rows_device, csc_cols_device));
    csc_rows.resize(nnz);
    csc_cols.resize(n + 1);
    csc_vals.resize(nnz);
    HPCC_CHECK(hcMemcpy(csc_rows.data(), csc_rows_device, nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csc_cols.data(), csc_cols_device, (n + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csc_vals.data(), csc_vals_device, nnz * sizeof(float), hcMemcpyDeviceToHost));
    // step 5: check results
    int abs_row_err = AbsoluteError(csr_rows_golden, csr_rows);
    int abs_col_err = AbsoluteError(csr_cols_golden, csr_cols);
    float val_err = RelativeError(csr_vals_golden, csr_vals);
    printf("Absolute dense2csr error of row is: %d\n", abs_row_err);
    printf("Absolute dense2csr error of col is: %d\n", abs_col_err);
    printf("Relative dense2csr error of val is: %f\n", val_err);
    if (abs_row_err > 0 || abs_col_err > 0 || val_err > std::numeric_limits<float>::min()) {
        return -1;
    }
    abs_row_err = AbsoluteError(csc_rows_golden, csc_rows);
    abs_col_err = AbsoluteError(csc_cols_golden, csc_cols);
    val_err = RelativeError(csc_vals_golden, csc_vals);
    printf("Absolute dense2csc error of row is: %d\n", abs_row_err);
    printf("Absolute dense2csc error of col is: %d\n", abs_col_err);
    printf("Relative dense2csc error of val is: %f\n", val_err);
    if (abs_row_err > 0 || abs_col_err > 0 || val_err > std::numeric_limits<float>::min()) {
        return -2;
    }
    // step 6: release device resources
    HPCC_CHECK(hcFree(dense_matrix_device));
    HPCC_CHECK(hcFree(nnz_per_row_device));
    HPCC_CHECK(hcFree(csr_vals_device));
    HPCC_CHECK(hcFree(csr_rows_device));
    HPCC_CHECK(hcFree(csr_cols_device));
    HPCC_CHECK(hcFree(csc_vals_device));
    HPCC_CHECK(hcFree(csc_rows_device));
    HPCC_CHECK(hcFree(csc_cols_device));
    HPCC_CHECK(hcFree(nnz_per_column_device));
    HCSP_CHECK(hcsparseDestroy(handle));
    HCSP_CHECK(hcsparseDestroyMatDescr(hcsp_descr_A));

    return 0;
}
