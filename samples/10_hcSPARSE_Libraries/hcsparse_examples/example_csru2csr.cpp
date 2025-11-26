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
     *  csru_rows = |   0   3   5   8   10   |
     *  csru_cols = |   0   3   2   4   1   0   3   2   1   3   |
     *  csru_vals = |   1   -3  2   1   4   5   7   6   8   9   |
     *  Exact solution:
     *  csr_rows = |   0   3   5   8   10   |
     *  csr_cols = |   0   2   3   1   4   0   2   3   1   3   |
     *  csr_vals = |   1   2   -3  4   1   5   6   7   8   9   |
     */

    // step 1: construct, read, or convert csr format to get input matrix
    const int row_num = 4;
    const int col_num = 5;
    const int nnz = 10;
    std::vector<int> csru_rows = {0, 3, 5, 8, 10};
    std::vector<int> csru_cols = {0, 3, 2, 4, 1, 0, 3, 2, 1, 3};
    std::vector<float> csru_vals = {1, -3, 2, 1, 4, 5, 7, 6, 8, 9};
    std::vector<int> csr_rows(row_num + 1, 0);
    std::vector<int> csr_cols(nnz, 0);
    std::vector<float> csr_vals(nnz, 0);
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

    HPCC_CHECK(hcMalloc((void **)&csr_rows_device, (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_cols_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_val_device, nnz * sizeof(float)));

    HPCC_CHECK(hcMemcpy(csr_rows_device, csru_rows.data(), (row_num + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_cols_device, csru_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_val_device, csru_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call csru2csr kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseMatDescr_t hcsp_descr_A;
    hcsparseCsru2csrInfo_t info = nullptr;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(hcsp_descr_A)));
    HCSP_CHECK(hcsparseSetMatType(hcsp_descr_A, HCSPARSE_MATRIX_TYPE_GENERAL));
    HCSP_CHECK(hcsparseSetMatIndexBase(hcsp_descr_A, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseCreateCsru2csrInfo(&info));
    void *temp_buffer = nullptr;
    size_t buffer_size = 0;
    HCSP_CHECK(hcsparseScsru2csr_bufferSizeExt(handle, row_num, col_num, nnz, csr_val_device, csr_rows_device,
                                               csr_cols_device, info, &buffer_size));
    HPCC_CHECK(hcMalloc((void **)&temp_buffer, buffer_size));

    HCSP_CHECK(hcsparseScsru2csr(handle, row_num, col_num, nnz, hcsp_descr_A, csr_val_device, csr_rows_device,
                                 csr_cols_device, info, temp_buffer));

    HPCC_CHECK(hcMemcpy(csr_rows.data(), csr_rows_device, (row_num + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csr_cols.data(), csr_cols_device, (nnz) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csr_vals.data(), csr_val_device, (nnz) * sizeof(float), hcMemcpyDeviceToHost));

    // step 5: check results
    int abs_row_err = AbsoluteError(csr_rows_golden, csr_rows);
    int abs_col_err = AbsoluteError(csr_cols_golden, csr_cols);
    float val_err = RelativeError(csr_vals_golden, csr_vals);
    printf("Csru2csr's absolute error of row is: %d\n", abs_row_err);
    printf("Csru2csr's absolute error of col is: %d\n", abs_col_err);
    printf("Csru2csr's relative error of val is: %f\n", val_err);

    // step 6: call csr2csru kernel api
    HCSP_CHECK(hcsparseScsr2csru(handle, row_num, col_num, nnz, hcsp_descr_A, csr_val_device, csr_rows_device,
                                 csr_cols_device, info, temp_buffer));

    HPCC_CHECK(hcMemcpy(csr_rows.data(), csr_rows_device, (row_num + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csr_cols.data(), csr_cols_device, (nnz) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(csr_vals.data(), csr_val_device, (nnz) * sizeof(float), hcMemcpyDeviceToHost));

    // step 7: check results
    int abs_row_err_ = AbsoluteError(csru_rows, csr_rows);
    int abs_col_err_ = AbsoluteError(csru_cols, csr_cols);
    float val_err_ = RelativeError(csru_vals, csr_vals);
    printf("Csr2csru's absolute error of row is: %d\n", abs_row_err_);
    printf("Csr2csru's absolute error of col is: %d\n", abs_col_err_);
    printf("Csr2csru's relative error of val is: %f\n", val_err_);

    // step 8: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HCSP_CHECK(hcsparseDestroyMatDescr(hcsp_descr_A));
    HCSP_CHECK(hcsparseDestroyCsru2csrInfo(info));
    HPCC_CHECK(hcFree(csr_rows_device));
    HPCC_CHECK(hcFree(csr_cols_device));
    HPCC_CHECK(hcFree(csr_val_device));
    HPCC_CHECK(hcFree(temp_buffer));

    if (abs_row_err > 0 || abs_col_err > 0 || val_err > std::numeric_limits<float>::min() || abs_row_err_ > 0 ||
        abs_col_err_ > 0 || val_err_ > std::numeric_limits<float>::min()) {
        return -1;
    }

    return 0;
}
