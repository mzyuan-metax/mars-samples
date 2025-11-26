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
     *  Exact solution:
     *  csc_rows = |   0   2   1   3   0   2   0   2   3   1   |
     *  csc_cols = |   0   2   4   6   9   10   |
     *  csc_vals = |   1   5   4   8   2   6   -3  7   9   1  |
     */

    // step 1: construct, read, or convert csr format to get input matrix
    const int row_num = 4;
    const int col_num = 5;
    const int nnz = 10;
    std::vector<int> csr_rows = {0, 3, 5, 8, 10};
    std::vector<int> csr_cols = {0, 2, 3, 1, 4, 0, 2, 3, 1, 3};
    std::vector<float> csr_vals = {1, 2, -3, 4, 1, 5, 6, 7, 8, 9};
    std::vector<float> csc_vals(nnz, 0);
    std::vector<int> csc_rows(nnz, 0);
    std::vector<int> csc_cols(col_num + 1, 0);
    hcsparseAction_t csr2csc_action = HCSPARSE_ACTION_NUMERIC;

    // step 2: set golden data
    // row major csr sparse matrix, row and column index base is 0
    std::vector<int> csc_rows_golden = {0, 2, 1, 3, 0, 2, 0, 2, 3, 1};
    std::vector<int> csc_cols_golden = {0, 2, 4, 6, 9, 10};
    std::vector<float> csc_vals_golden = {1, 5, 4, 8, 2, 6, -3, 7, 9, 1};

    // step 3: allocate and initialize device memory
    // csr list in device
    float *csr_val_device = nullptr;
    int *csr_rows_device = nullptr;
    int *csr_cols_device = nullptr;

    float *csc_val_device = nullptr;
    int *csc_rows_device = nullptr;
    int *csc_cols_device = nullptr;

    HPCC_CHECK(hcMalloc((void **)&csr_rows_device, (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_cols_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_val_device, nnz * sizeof(float)));

    HPCC_CHECK(hcMemcpy(csr_rows_device, csr_rows.data(), (row_num + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_cols_device, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_val_device, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));

    HPCC_CHECK(hcMalloc((void **)&csc_rows_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csc_cols_device, (col_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csc_val_device, nnz * sizeof(float)));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    void *temp_buffer = nullptr;
    size_t buffer_size = 0;
    HCSP_CHECK(hcsparseCsr2cscEx2_bufferSize(handle, row_num, col_num, nnz, csr_val_device, csr_rows_device,
                                             csr_cols_device, csc_val_device, csc_cols_device, csc_rows_device,
                                             HPCC_R_32F, csr2csc_action, HCSPARSE_INDEX_BASE_ZERO,
                                             HCSPARSE_CSR2CSC_ALG1, &buffer_size));
    HPCC_CHECK(hcMalloc((void **)&temp_buffer, buffer_size));

    HCSP_CHECK(hcsparseCsr2cscEx2(handle, row_num, col_num, nnz, csr_val_device, csr_rows_device, csr_cols_device,
                                  csc_val_device, csc_cols_device, csc_rows_device, HPCC_R_32F, csr2csc_action,
                                  HCSPARSE_INDEX_BASE_ZERO, HCSPARSE_CSR2CSC_ALG1, temp_buffer));

    HPCC_CHECK(hcMemcpy(csc_rows.data(), csc_rows_device, nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csc_cols.data(), csc_cols_device, (col_num + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csc_vals.data(), csc_val_device, nnz * sizeof(float), hcMemcpyDeviceToHost));

    // step 5: check results
    int abs_row_err = AbsoluteError(csc_rows_golden, csc_rows);
    int abs_col_err = AbsoluteError(csc_cols_golden, csc_cols);
    float val_err = RelativeError(csc_vals_golden, csc_vals);
    printf("Absolute error of row is: %d\n", abs_row_err);
    printf("Absolute error of col is: %d\n", abs_col_err);
    printf("Relative error of val is: %f\n", val_err);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(csr_rows_device));
    HPCC_CHECK(hcFree(csr_cols_device));
    HPCC_CHECK(hcFree(csr_val_device));
    HPCC_CHECK(hcFree(csc_rows_device));
    HPCC_CHECK(hcFree(csc_cols_device));
    HPCC_CHECK(hcFree(csc_val_device));
    HPCC_CHECK(hcFree(temp_buffer));

    if (abs_row_err > 0 || abs_col_err > 0 || val_err > std::numeric_limits<float>::min()) {
        return -1;
    }

    return 0;
}
