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
     *
     *  csr_rows = |   0   3   5   8   10   |
     *  csr_cols = |   0   2   3   1   4   0   2   3   1   3   |
     *  csr_vals = |   1   2  -3   4   1   5   6   7   8   9   |
     *
     *  csc_rows = |   0   2   1   3   0   2   0   2   3   1   |
     *  csc_cols = |   0   2   4   6   9   10   |
     *  csc_vals = |   1   5   4   8   2   6   -3  7   9   1  |
     *  Exact solution:
     *
     *  dense_matrix = | 1  0  5  0  0  4  0  8  2  0  6  0  -3  0  7  9  0  1  0  0 |
     */

    // step 1: construct, read, or convert sparse format to get input matrix
    int m = 4;
    int n = 5;
    int lda = 4;
    int nnz = 10;
    int dense_size = lda * n;
    // row major csr sparse matrix, row and column index base is 0
    std::vector<int> csr_rows = {0, 3, 5, 8, 10};
    std::vector<int> csr_cols = {0, 2, 3, 1, 4, 0, 2, 3, 1, 3};
    std::vector<float> csr_vals = {1, 2, -3, 4, 1, 5, 6, 7, 8, 9};
    // column major csc sparse matrix, row and column index base is 0
    std::vector<int> csc_rows = {0, 2, 1, 3, 0, 2, 0, 2, 3, 1};
    std::vector<int> csc_cols = {0, 2, 4, 6, 9, 10};
    std::vector<float> csc_vals = {1, 5, 4, 8, 2, 6, -3, 7, 9, 1};
    std::vector<float> csr2dense_matrix(lda * n);
    std::vector<float> csc2dense_matrix(lda * n);

    // step 2: set golden data
    std::vector<float> dense_matrix_golden = {1, 0, 5, 0, 0, 4, 0, 8, 2, 0, 6, 0, -3, 0, 7, 9, 0, 1, 0, 0};

    // step 3: allocate and initialize device memory
    // dense matrix in device
    float *dense_matrix_device = nullptr;
    HPCC_CHECK(hcMalloc((void **)&dense_matrix_device, lda * n * sizeof(float)));
    // csr list in device
    float *csr_vals_device = nullptr;
    int *csr_rows_device = nullptr;
    int *csr_cols_device = nullptr;
    HPCC_CHECK(hcMalloc((void **)&csr_rows_device, (m + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_cols_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csr_vals_device, nnz * sizeof(float)));
    HPCC_CHECK(hcMemcpy(csr_rows_device, csr_rows.data(), (m + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_cols_device, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csr_vals_device, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    // csc list in device
    float *csc_vals_device = nullptr;
    int *csc_rows_device = nullptr;
    int *csc_cols_device = nullptr;
    HPCC_CHECK(hcMalloc((void **)&csc_rows_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csc_cols_device, (n + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&csc_vals_device, nnz * sizeof(float)));
    HPCC_CHECK(hcMemcpy(csc_rows_device, csc_rows.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csc_cols_device, csc_cols.data(), (n + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(csc_vals_device, csc_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseMatDescr_t hcsp_descr_A;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&(hcsp_descr_A)));
    HCSP_CHECK(hcsparseSetMatIndexBase(hcsp_descr_A, HCSPARSE_INDEX_BASE_ZERO));
    // from csr
    HCSP_CHECK(hcsparseScsr2dense(handle, m, n, hcsp_descr_A, csr_vals_device, csr_rows_device, csr_cols_device,
                                  dense_matrix_device, lda));
    HPCC_CHECK(
        hcMemcpy(csr2dense_matrix.data(), dense_matrix_device, dense_size * sizeof(float), hcMemcpyDeviceToHost));
    // from csc
    HCSP_CHECK(hcsparseScsc2dense(handle, m, n, hcsp_descr_A, csc_vals_device, csc_rows_device, csc_cols_device,
                                  dense_matrix_device, lda));
    HPCC_CHECK(
        hcMemcpy(csc2dense_matrix.data(), dense_matrix_device, dense_size * sizeof(float), hcMemcpyDeviceToHost));

    // step 5: check results
    float val_err = RelativeError(dense_matrix_golden, csr2dense_matrix);
    printf("Relative csr2dense error of val is: %f\n", val_err);
    if (val_err > std::numeric_limits<float>::min()) {
        return -2;
    }
    val_err = RelativeError(dense_matrix_golden, csc2dense_matrix);
    printf("Relative csc2dense error of val is: %f\n", val_err);
    if (val_err > std::numeric_limits<float>::min()) {
        return -3;
    }

    // step 6: release device resources
    HPCC_CHECK(hcFree(dense_matrix_device));
    HPCC_CHECK(hcFree(csr_vals_device));
    HPCC_CHECK(hcFree(csr_rows_device));
    HPCC_CHECK(hcFree(csr_cols_device));
    HPCC_CHECK(hcFree(csc_vals_device));
    HPCC_CHECK(hcFree(csc_rows_device));
    HPCC_CHECK(hcFree(csc_cols_device));
    HCSP_CHECK(hcsparseDestroy(handle));
    HCSP_CHECK(hcsparseDestroyMatDescr(hcsp_descr_A));
    return 0;
}
