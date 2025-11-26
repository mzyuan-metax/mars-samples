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
     *  A_csr_rows = |   0   3   5   8   10   |
     *  A_csr_cols = |   0   2   3   1   4   0   2   3   1   3   |
     *  A_csr_vals = |   1   2   3   4   1   5   6   7   8   9   |
     *  tol = 3.0
     *  Exact solution:
     *  csr_rows_C = |   0   0   1   4   6   |
     *  csr_cols_C = |   1   0   2   3   1   3   |
     *  csr_vals_C = |   4   5   6   7   8   9   |
     */

    // step 1: construct, read, or convert csr format to get input matrix
    // row major csr sparse matrix, row and column index base is 0
    const int row_num = 4;
    const int col_num = 5;
    const int nnz = 10;
    std::vector<int> csr_rows = {0, 3, 5, 8, 10};
    std::vector<int> csr_cols = {0, 2, 3, 1, 4, 0, 2, 3, 1, 3};
    std::vector<float> csr_vals = {1, 2, -3, 4, 1, 5, 6, 7, 8, 9};
    float tol = 3.0;
    int nnz_C = 0;
    std::vector<float> csr_vals_C;
    std::vector<int> csr_rows_C;
    std::vector<int> csr_cols_C;

    // step 2: set golden data
    int nnz_C_golden = 6;
    std::vector<int> csr_rows_C_golden = {0, 0, 1, 4, 6};
    std::vector<int> csr_cols_C_golden = {1, 0, 2, 3, 1, 3};
    std::vector<float> csr_vals_C_golden = {4, 5, 6, 7, 8, 9};

    // step 3: allocate and initialize device memory
    float *csr_vals_device = nullptr;
    int *csr_rows_device = nullptr;
    int *csr_cols_device = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(csr_vals_device), nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(csr_rows_device), (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(csr_cols_device), nnz * sizeof(int)));
    HPCC_CHECK(hcMemcpy(csr_vals_device, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_rows_device, csr_rows.data(), (row_num + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_cols_device, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));

    float *csr_compress_vals_device = nullptr;
    int *csr_compress_rows_device = nullptr;
    int *csr_compress_cols_device = nullptr;
    int *nnz_per_row;

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseMatDescr_t hcsp_descr_A;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(hcsp_descr_A)));
    HCSP_CHECK(hcsparseSetMatIndexBase(hcsp_descr_A, HCSPARSE_INDEX_BASE_ZERO));
    HPCC_CHECK(hcMalloc((void **)&nnz_per_row, row_num * sizeof(int)));
    HCSP_CHECK(hcsparseSnnz_compress(handle, row_num, hcsp_descr_A, csr_vals_device, csr_rows_device, nnz_per_row,
                                     &nnz_C, tol));

    HPCC_CHECK(hcMalloc((void **)&csr_compress_rows_device, (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_compress_cols_device, nnz_C * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_compress_vals_device, nnz_C * sizeof(float)));
    HCSP_CHECK(hcsparseScsr2csr_compress(handle, row_num, col_num, hcsp_descr_A, csr_vals_device, csr_cols_device,
                                         csr_rows_device, nnz, nnz_per_row, csr_compress_vals_device,
                                         csr_compress_cols_device, csr_compress_rows_device, tol));

    csr_rows_C.resize(row_num + 1);
    csr_cols_C.resize(nnz_C);
    csr_vals_C.resize(nnz_C);
    HPCC_CHECK(
        hcMemcpy(csr_rows_C.data(), csr_compress_rows_device, (row_num + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csr_cols_C.data(), csr_compress_cols_device, nnz_C * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csr_vals_C.data(), csr_compress_vals_device, nnz_C * sizeof(float), hcMemcpyDeviceToHost));

    // step 5: check results
    int abs_row_err = AbsoluteError(csr_rows_C_golden, csr_rows_C);
    int abs_col_err = AbsoluteError(csr_cols_C_golden, csr_cols_C);
    float val_err = RelativeError(csr_vals_C_golden, csr_vals_C);
    printf("Absolute error of row is: %d\n", abs_row_err);
    printf("Absolute error of col is: %d\n", abs_col_err);
    printf("Relative error of val is: %f\n", val_err);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HCSP_CHECK(hcsparseDestroyMatDescr(hcsp_descr_A));
    HPCC_CHECK(hcFree(csr_vals_device));
    HPCC_CHECK(hcFree(csr_rows_device));
    HPCC_CHECK(hcFree(csr_cols_device));
    HPCC_CHECK(hcFree(nnz_per_row));
    HPCC_CHECK(hcFree(csr_compress_vals_device));
    HPCC_CHECK(hcFree(csr_compress_rows_device));
    HPCC_CHECK(hcFree(csr_compress_cols_device));

    if (abs_row_err > 0 || abs_col_err > 0 || val_err > std::numeric_limits<float>::min()) {
        return -1;
    }

    return 0;
}
