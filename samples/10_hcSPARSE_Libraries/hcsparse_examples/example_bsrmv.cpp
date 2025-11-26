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
     *  y = alpha * op(A) dot x + beta * y：
     *      |   1   0   2   -3  |
     *      |   0   4   0   0   |
     *  A = |   5   0   6   7   |
     *      |   0   8   0   9   |4x4
     *
     *  x = |   1   2   3   -2  |
     *  y = |   0.5 0   4   2   |
     *  alpha = 0.5
     *  beta  = 2.0
     *  Exact solution:
     *  y = |   7.5  4  12.5 3  |
     */

    // step 1: construct or read sparse matrix from file
    const int row_num = 4;
    const int col_num = 4;
    const int nnz = 9;
    const float alpha = 0.5f;
    const float beta = 2.0f;
    std::vector<int> csr_rows = {0, 3, 4, 7, 9};
    std::vector<int> csr_cols = {0, 2, 3, 1, 0, 2, 3, 1, 3};
    std::vector<float> csr_vals = {1, 2, -3, 4, 5, 6, 7, 8, 9};

    // step 2: set input and golden data
    std::vector<float> y_res(row_num, 0);
    std::vector<float> x = {1, 2, 3, -2};
    std::vector<float> y_init = {0.5, 0, 4, 2};
    std::vector<float> y_golden = {7.5, 4, 12.5, 3};
    int block_dim = 2;
    hcsparseDirection_t dir = HCSPARSE_DIRECTION_COLUMN;
    int base, nnzb;
    int mb = (row_num + block_dim - 1) / block_dim;
    int nb = (col_num + block_dim - 1) / block_dim;

    // step 3: allocate and initialize device memory
    int *d_csr_rows = nullptr;
    int *d_csr_cols = nullptr;
    float *d_csr_vals = nullptr;
    int *d_bsr_row_ptr = nullptr;
    int *d_bsr_col_ind = nullptr;
    float *d_bsr_val = nullptr;
    float *d_x = nullptr;
    float *d_y = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_csr_rows), (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_cols), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_vals), nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&d_bsr_row_ptr, sizeof(int) * (mb + 1)));
    HPCC_CHECK(hcMalloc((void **)&(d_x), col_num * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_y), row_num * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_csr_rows, csr_rows.data(), (row_num + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_cols, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_vals, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_x, x.data(), col_num * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_y, y_init.data(), row_num * sizeof(float), hcMemcpyHostToDevice));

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

    HCSP_CHECK(hcsparseXcsr2bsrNnz(handle, dir, row_num, col_num, descrA, d_csr_rows, d_csr_cols, block_dim, descrC,
                                   d_bsr_row_ptr, &nnzb));
    HPCC_CHECK(hcMalloc((void **)&d_bsr_col_ind, sizeof(int) * nnzb));
    HPCC_CHECK(hcMalloc((void **)&d_bsr_val, sizeof(float) * (block_dim * block_dim) * nnzb));
    HCSP_CHECK(hcsparseScsr2bsr(handle, dir, row_num, col_num, descrA, d_csr_vals, d_csr_rows, d_csr_cols, block_dim,
                                descrC, d_bsr_val, d_bsr_row_ptr, d_bsr_col_ind));

    // step 5: call bsrmv kernel api
    HCSP_CHECK(hcsparseSbsrmv(handle, dir, HCSPARSE_OPERATION_NON_TRANSPOSE, mb, nb, nnzb, &alpha, descrC, d_bsr_val,
                              d_bsr_row_ptr, d_bsr_col_ind, block_dim, d_x, &beta, d_y));

    // step 6: check results
    HPCC_CHECK(hcMemcpy(y_res.data(), d_y, row_num * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(y_golden, y_res);
    printf("Relative error of hcsparse bsr spmv example is: %le\n", eps);

    // step 7: release device resources
    HCSP_CHECK(hcsparseDestroyMatDescr(descrA));
    HCSP_CHECK(hcsparseDestroyMatDescr(descrC));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(d_csr_rows));
    HPCC_CHECK(hcFree(d_csr_cols));
    HPCC_CHECK(hcFree(d_csr_vals));
    HPCC_CHECK(hcFree(d_bsr_row_ptr));
    HPCC_CHECK(hcFree(d_bsr_col_ind));
    HPCC_CHECK(hcFree(d_bsr_val));
    HPCC_CHECK(hcFree(d_x));
    HPCC_CHECK(hcFree(d_y));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
