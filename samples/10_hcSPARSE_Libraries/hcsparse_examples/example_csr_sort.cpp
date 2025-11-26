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
     *  csr_rows = |   0   3   5   8   10   |
     *  csr_cols = |   0   3   2   4   1   0   3   2   1   3   |
     *  csr_vals = |   1   -3  2   1   4   5   7   6   8   9   |
     *  Exact solution:
     *  sorted_csr_rows = |   0   3   5   8   10   |
     *  sorted_csr_cols = |   0   2   3   1   4   0   2   3   1   3   |
     *  sorted_csr_vals = |   1   2   -3  4   1   5   6   7   8   9   |
     */

    // step 1: construct, read, or convert csr format to get input matrix
    const int row_num = 4;
    const int col_num = 5;
    const int nnz = 10;
    std::vector<int> csr_rows = {0, 3, 5, 8, 10};
    std::vector<int> csr_cols = {0, 3, 2, 4, 1, 0, 3, 2, 1, 3};
    std::vector<float> csr_vals = {1, -3, 2, 1, 4, 5, 7, 6, 8, 9};
    std::vector<int> sorted_csr_rows(row_num + 1, 0);
    std::vector<int> sorted_csr_cols(nnz, 0);
    std::vector<float> sorted_csr_vals(nnz, 0);

    // step 2: set golden data
    // row major csr sparse matrix, row and column index base is 0
    std::vector<int> csr_rows_golden = {0, 3, 5, 8, 10};
    std::vector<int> csr_cols_golden = {0, 2, 3, 1, 4, 0, 2, 3, 1, 3};
    std::vector<float> csr_vals_golden = {1, 2, -3, 4, 1, 5, 6, 7, 8, 9};

    // step 3: allocate and initialize device memory
    // csr list in device
    float *csr_val_device = nullptr;
    int *csr_rows_device = nullptr;
    int *csr_cols_device = nullptr;
    int *perm = nullptr;
    float *sorted_csr_val_device = nullptr;

    HPCC_CHECK(hcMalloc((void **)&csr_rows_device, (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_cols_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_val_device, nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&sorted_csr_val_device, nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&perm, sizeof(int) * nnz));

    HPCC_CHECK(hcMemcpy(csr_rows_device, csr_rows.data(), (row_num + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_cols_device, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_val_device, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseMatDescr_t hcsp_descr_A;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&hcsp_descr_A));
    HCSP_CHECK(hcsparseSetMatIndexBase(hcsp_descr_A, HCSPARSE_INDEX_BASE_ZERO));
    void *temp_buffer = nullptr;
    size_t buffer_size = 0;
    HCSP_CHECK(
        hcsparseXcsrsort_bufferSizeExt(handle, row_num, col_num, nnz, csr_rows_device, csr_cols_device, &buffer_size));
    buffer_size = std::max(buffer_size, MIN_BUFFER_SIZE);
    HPCC_CHECK(hcMalloc((void **)&temp_buffer, buffer_size));
    HCSP_CHECK(hcsparseCreateIdentityPermutation(handle, nnz, perm));

    HCSP_CHECK(hcsparseXcsrsort(handle, row_num, col_num, nnz, hcsp_descr_A, csr_rows_device, csr_cols_device, perm,
                                temp_buffer));
    HCSP_CHECK(hcsparseSgthr(handle, nnz, csr_val_device, sorted_csr_val_device, perm, HCSPARSE_INDEX_BASE_ZERO));

    HPCC_CHECK(hcMemcpy(sorted_csr_rows.data(), csr_rows_device, (row_num + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(sorted_csr_cols.data(), csr_cols_device, (nnz) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(sorted_csr_vals.data(), sorted_csr_val_device, (nnz) * sizeof(float), hcMemcpyDeviceToHost));

    // step 5: check results
    int abs_row_err = AbsoluteError(csr_rows_golden, sorted_csr_rows);
    int abs_col_err = AbsoluteError(csr_cols_golden, sorted_csr_cols);
    float val_err = RelativeError(csr_vals_golden, sorted_csr_vals);
    printf("Absolute error of row is: %d\n", abs_row_err);
    printf("Absolute error of col is: %d\n", abs_col_err);
    printf("Relative error of val is: %f\n", val_err);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HCSP_CHECK(hcsparseDestroyMatDescr(hcsp_descr_A));
    HPCC_CHECK(hcFree(csr_rows_device));
    HPCC_CHECK(hcFree(csr_cols_device));
    HPCC_CHECK(hcFree(csr_val_device));
    HPCC_CHECK(hcFree(sorted_csr_val_device));
    HPCC_CHECK(hcFree(perm));
    HPCC_CHECK(hcFree(temp_buffer));

    if (abs_row_err > 0 || abs_col_err > 0 || val_err > std::numeric_limits<float>::min()) {
        return -1;
    }
    return 0;
}
