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
     *      |   1   0   2   -3  |
     *      |   0   4   0   0   |
     *  A = |   5   0   6   7   |
     *      |   0   8   0   9   |4x4
     *
     *  A_csr_rows = |   0   3   4   7   9   |
     *  A_csr_cols = |   0   2   3   1   0   2   3   1   3   |
     *  A_csr_vals = |   1   2  -3   4   5   6   7   8   9   |
     *  row block dim = 2
     *  col block dim = 2
     *  dir = HCSPARSE_DIRECTION_COLUMN
     *  Exact solution:
     *  A_bsr_rows = |   0   2   4   |
     *  A_bsr_cols = |   0   1   0   1   |
     *  A_bsr_vals = |   1   0   0   4   2   0   -3   0   5   0   0   8   6   0   7   9   |
     */

    // step 1: construct or read sparse matrix from file
    const int row_num = 4;
    const int col_num = 4;
    const int nnz = 9;
    int row_block_dim = 2;
    int col_block_dim = 2;
    int mb = (row_num + row_block_dim - 1) / row_block_dim;
    int nb = (col_num + col_block_dim - 1) / col_block_dim;
    hcsparseDirection_t dir = HCSPARSE_DIRECTION_COLUMN;
    std::vector<int> csr_rows = {0, 3, 4, 7, 9};
    std::vector<int> csr_cols = {0, 2, 3, 1, 0, 2, 3, 1, 3};
    std::vector<float> csr_vals = {1, 2, -3, 4, 5, 6, 7, 8, 9};

    // step 2: set input and golden data
    std::vector<int> bsr_rows_res;
    std::vector<int> bsr_cols_res;
    std::vector<float> bsr_vals_res;
    std::vector<int> bsr_rows_golden = {0, 2, 4};
    std::vector<int> bsr_cols_golden = {0, 1, 0, 1};
    std::vector<float> bsr_vals_golden = {1, 0, 0, 4, 2, 0, -3, 0, 5, 0, 0, 8, 6, 0, 7, 9};
    int nnzb;

    // step 3: allocate and initialize device memory
    int *d_csr_rows = nullptr;
    int *d_csr_cols = nullptr;
    float *d_csr_vals = nullptr;
    int *d_bsr_row_ptr = nullptr;
    int *d_bsr_col_ind = nullptr;
    float *d_bsr_val = nullptr;
    HPCC_CHECK(hcMalloc((void **)&d_bsr_row_ptr, sizeof(int) * (mb + 1)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_rows), (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_cols), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_vals), nnz * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_csr_rows, csr_rows.data(), (row_num + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_cols, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_vals, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call conversion api
    hcsparseHandle_t handle = nullptr;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    hcsparseMatDescr_t descrA;
    hcsparseMatDescr_t descrC;
    HCSP_CHECK(hcsparseCreateMatDescr(&(descrA)));
    HCSP_CHECK(hcsparseSetMatType(descrA, HCSPARSE_MATRIX_TYPE_GENERAL));
    HCSP_CHECK(hcsparseSetMatIndexBase(descrA, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseCreateMatDescr(&(descrC)));
    HCSP_CHECK(hcsparseSetMatType(descrC, HCSPARSE_MATRIX_TYPE_GENERAL));
    HCSP_CHECK(hcsparseSetMatIndexBase(descrC, HCSPARSE_INDEX_BASE_ZERO));
    int buffer_size;
    HCSP_CHECK(hcsparseScsr2gebsr_bufferSize(handle, dir, row_num, col_num, descrA, d_csr_vals, d_csr_rows, d_csr_cols,
                                             row_block_dim, col_block_dim, &buffer_size));
    void *temp_buffer = nullptr;
    HPCC_CHECK(hcMalloc(&temp_buffer, buffer_size));
    HCSP_CHECK(hcsparseXcsr2gebsrNnz(handle, dir, row_num, col_num, descrA, d_csr_rows, d_csr_cols, descrC,
                                     d_bsr_row_ptr, row_block_dim, col_block_dim, &nnzb, temp_buffer));
    HPCC_CHECK(hcMalloc((void **)&d_bsr_col_ind, sizeof(int) * nnzb));
    HPCC_CHECK(hcMalloc((void **)&d_bsr_val, sizeof(float) * (row_block_dim * col_block_dim) * nnzb));
    HCSP_CHECK(hcsparseScsr2gebsr(handle, dir, row_num, col_num, descrA, d_csr_vals, d_csr_rows, d_csr_cols, descrC,
                                  d_bsr_val, d_bsr_row_ptr, d_bsr_col_ind, row_block_dim, col_block_dim, temp_buffer));

    bsr_rows_res.resize(mb + 1);
    bsr_cols_res.resize(nnzb);
    bsr_vals_res.resize((row_block_dim * col_block_dim) * nnzb);

    HPCC_CHECK(hcMemcpy(bsr_rows_res.data(), d_bsr_row_ptr, sizeof(int) * (mb + 1), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(bsr_cols_res.data(), d_bsr_col_ind, sizeof(int) * nnzb, hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(bsr_vals_res.data(), d_bsr_val, sizeof(float) * (row_block_dim * col_block_dim) * nnzb,
                        hcMemcpyDeviceToHost));

    // step 5: check results
    int abs_row_err = AbsoluteError(bsr_rows_golden, bsr_rows_res);
    int abs_col_err = AbsoluteError(bsr_cols_golden, bsr_cols_res);
    float val_err = RelativeError(bsr_vals_golden, bsr_vals_res);
    printf("Absolute csr2gebsr error of row is: %d\n", abs_row_err);
    printf("Absolute csr2gebsr error of col is: %d\n", abs_col_err);
    printf("Relative csr2gebsr error of val is: %e\n", val_err);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroyMatDescr(descrA));
    HCSP_CHECK(hcsparseDestroyMatDescr(descrC));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(d_csr_rows));
    HPCC_CHECK(hcFree(d_csr_cols));
    HPCC_CHECK(hcFree(d_csr_vals));
    HPCC_CHECK(hcFree(d_bsr_row_ptr));
    HPCC_CHECK(hcFree(d_bsr_col_ind));
    HPCC_CHECK(hcFree(d_bsr_val));
    HPCC_CHECK(hcFree(temp_buffer));

    if (abs_row_err > 0 || abs_col_err > 0 || val_err > std::numeric_limits<float>::min()) {
        return -1;
    }

    return 0;
}
