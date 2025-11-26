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
     *  coo_rows = |   2   0   0   1   3   2   2   0   3   1   |
     *  coo_cols = |   2   3   2   4   3   0   3   0   1   1   |
     *  coo_vals = |   6   -3  2   1   9   5   7   1   8   4   |
     *
     *  Exact solution:
     *  sorted_coo_rows_by_row = |   0   0   0   1   1   2   2   2   3   3   |
     *  sorted_coo_cols_by_row = |   0   2   3   1   4   0   2   3   1   3   |
     *  sorted_coo_vals_by_row = |   1   2   -3  4   1   5   6   7   8   9   |
     *
     *  sorted_coo_rows_by_column = |   0   2   1   3   0   2   0   2   3   1   |
     *  sorted_coo_cols_by_column = |   0   0   1   1   2   2   3   3   3   4   |
     *  sorted_coo_vals_by_column = |   1   5   4   8   2   6   -3  7   9   1   |
     */

    // step 1: construct, read, or convert coo format to get input matrix
    const int row_num = 4;
    const int col_num = 5;
    const int nnz = 10;
    std::vector<int> coo_rows = {2, 0, 0, 1, 3, 2, 2, 0, 3, 1};
    std::vector<int> coo_cols = {2, 3, 2, 4, 3, 0, 3, 0, 1, 1};
    std::vector<float> coo_vals = {6, -3, 2, 1, 9, 5, 7, 1, 8, 4};
    std::vector<int> sorted_coo_rows_by_row(nnz, 0);
    std::vector<int> sorted_coo_cols_by_row(nnz, 0);
    std::vector<float> sorted_coo_vals_by_row(nnz, 0);
    std::vector<int> sorted_coo_rows_by_column(nnz, 0);
    std::vector<int> sorted_coo_cols_by_column(nnz, 0);
    std::vector<float> sorted_coo_vals_by_column(nnz, 0);

    // step 2: set golden data
    // coo sparse matrix, row and column index base is 0
    std::vector<int> coo_rows_golden_by_row = {0, 0, 0, 1, 1, 2, 2, 2, 3, 3};
    std::vector<int> coo_cols_golden_by_row = {0, 2, 3, 1, 4, 0, 2, 3, 1, 3};
    std::vector<float> coo_vals_golden_by_row = {1, 2, -3, 4, 1, 5, 6, 7, 8, 9};

    std::vector<int> coo_rows_golden_by_column = {0, 2, 1, 3, 0, 2, 0, 2, 3, 1};
    std::vector<int> coo_cols_golden_by_column = {0, 0, 1, 1, 2, 2, 3, 3, 3, 4};
    std::vector<float> coo_vals_golden_by_column = {1, 5, 4, 8, 2, 6, -3, 7, 9, 1};

    // step 3: allocate and initialize device memory
    // coo list in device
    float *coo_val_device = nullptr;
    int *coo_rows_device = nullptr;
    int *coo_cols_device = nullptr;
    int *perm = nullptr;
    float *sorted_coo_val_device = nullptr;

    HPCC_CHECK(hcMalloc((void **)&coo_rows_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&coo_cols_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&coo_val_device, nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&sorted_coo_val_device, nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&perm, sizeof(int) * nnz));

    HPCC_CHECK(hcMemcpy(coo_rows_device, coo_rows.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(coo_cols_device, coo_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(coo_val_device, coo_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    HCSP_CHECK(hcsparseCreate(&(handle)));

    void *temp_buffer = nullptr;
    size_t buffer_size = 0;
    HCSP_CHECK(
        hcsparseXcoosort_bufferSizeExt(handle, row_num, col_num, nnz, coo_rows_device, coo_cols_device, &buffer_size));
    buffer_size = std::max(buffer_size, MIN_BUFFER_SIZE);
    HPCC_CHECK(hcMalloc((void **)&temp_buffer, buffer_size));

    HCSP_CHECK(hcsparseCreateIdentityPermutation(handle, nnz, perm));
    HCSP_CHECK(
        hcsparseXcoosortByRow(handle, row_num, col_num, nnz, coo_rows_device, coo_cols_device, perm, temp_buffer));
    HCSP_CHECK(hcsparseSgthr(handle, nnz, coo_val_device, sorted_coo_val_device, perm, HCSPARSE_INDEX_BASE_ZERO));

    HPCC_CHECK(hcMemcpy(sorted_coo_rows_by_row.data(), coo_rows_device, nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(sorted_coo_cols_by_row.data(), coo_cols_device, nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(
        hcMemcpy(sorted_coo_vals_by_row.data(), sorted_coo_val_device, nnz * sizeof(float), hcMemcpyDeviceToHost));

    HPCC_CHECK(hcMemcpy(coo_rows_device, coo_rows.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(coo_cols_device, coo_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(coo_val_device, coo_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));

    HCSP_CHECK(hcsparseCreateIdentityPermutation(handle, nnz, perm));
    HCSP_CHECK(
        hcsparseXcoosortByColumn(handle, row_num, col_num, nnz, coo_rows_device, coo_cols_device, perm, temp_buffer));
    HCSP_CHECK(hcsparseSgthr(handle, nnz, coo_val_device, sorted_coo_val_device, perm, HCSPARSE_INDEX_BASE_ZERO));

    HPCC_CHECK(hcMemcpy(sorted_coo_rows_by_column.data(), coo_rows_device, nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(sorted_coo_cols_by_column.data(), coo_cols_device, nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(
        hcMemcpy(sorted_coo_vals_by_column.data(), sorted_coo_val_device, nnz * sizeof(float), hcMemcpyDeviceToHost));

    // step 5: check results
    int abs_row_err_1 = AbsoluteError(coo_rows_golden_by_row, sorted_coo_rows_by_row);
    int abs_col_err_1 = AbsoluteError(coo_cols_golden_by_row, sorted_coo_cols_by_row);
    float val_err_1 = RelativeError(coo_vals_golden_by_row, sorted_coo_vals_by_row);
    printf("Coo row major sort's absolute error of row is: %d.\n", abs_row_err_1);
    printf("Coo row major sort's absolute error of col is: %d.\n", abs_col_err_1);
    printf("Coo row major sort's relative error of val is: %f.\n", val_err_1);

    int abs_row_err_2 = AbsoluteError(coo_rows_golden_by_column, sorted_coo_rows_by_column);
    int abs_col_err_2 = AbsoluteError(coo_cols_golden_by_column, sorted_coo_cols_by_column);
    float val_err_2 = RelativeError(coo_vals_golden_by_column, sorted_coo_vals_by_column);
    printf("Coo column major sort's absolute error of row is: %d.\n", abs_row_err_2);
    printf("Coo column major sort's absolute error of col is: %d.\n", abs_col_err_2);
    printf("Coo column major sort's relative error of val is: %f.\n", val_err_2);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(coo_rows_device));
    HPCC_CHECK(hcFree(coo_cols_device));
    HPCC_CHECK(hcFree(coo_val_device));
    HPCC_CHECK(hcFree(sorted_coo_val_device));
    HPCC_CHECK(hcFree(perm));
    HPCC_CHECK(hcFree(temp_buffer));

    if (abs_row_err_1 > 0 || abs_col_err_1 > 0 || val_err_1 > std::numeric_limits<float>::min()) {
        return -1;
    }

    if (abs_row_err_2 > 0 || abs_col_err_2 > 0 || val_err_2 > std::numeric_limits<float>::min()) {
        return -2;
    }
    return 0;
}
