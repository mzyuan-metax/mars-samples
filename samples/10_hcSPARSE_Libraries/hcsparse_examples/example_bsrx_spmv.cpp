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
     *
     *  block dim = 2
     *  dir = HCSPARSE_DIRECTION_COLUMN
     *  nnzb = 4
     *  bsr_rows = |   0   2   4   |
     *  bsr_cols = |   0   1   0   1   |
     *  bsr_vals = |   1   0   0   4   2   0   -3   0   5   0   0   8   6   0   7   9   |
     *  bsrx_rows = |   0   2   |
     *  bsrx_ends = |   2   4   |
     *
     *  mask size = 1
     *  mask ptr = | 0 |
     *
     *  Exact solution:
     *  y = |  7.5  4  4  2  |
     */

    // step 1: construct or read sparse matrix from file
    const int row_num = 4;
    const int col_num = 4;
    const int nnzb = 4;
    const float alpha = 0.5f;
    const float beta = 2.0f;
    hcsparseDirection_t dir = HCSPARSE_DIRECTION_COLUMN;
    int blockDim = 2;
    int mb = (row_num + blockDim - 1) / blockDim;
    int nb = (col_num + blockDim - 1) / blockDim;
    std::vector<int> bsr_rows = {0, 2, 4};
    std::vector<int> bsrx_rows = {0, 2};
    std::vector<int> bsrx_ends = {2, 4};
    std::vector<int> bsr_cols = {0, 1, 0, 1};
    std::vector<float> bsr_vals = {1, 0, 0, 4, 2, 0, -3, 0, 5, 0, 0, 8, 6, 0, 7, 9};

    // step 2: set input and golden data
    int mask_size = 1;
    std::vector<int> mask_ptr = {0};
    std::vector<float> x = {1, 2, 3, -2};
    std::vector<float> y_init = {0.5, 0, 4, 2};
    std::vector<float> y_golden = {7.5, 4, 4, 2};
    std::vector<float> y_res(row_num, 0);

    // step 3: allocate and initialize device memory
    int *d_bsrx_row_ptr;
    int *d_bsrx_end_ptr;
    int *d_bsr_col_ind;
    int *d_mask_ptr;
    float *d_bsr_val;
    float *d_x = nullptr;
    float *d_y = nullptr;
    HPCC_CHECK(hcMalloc((void **)&d_bsrx_row_ptr, sizeof(int) * mb));
    HPCC_CHECK(hcMalloc((void **)&d_bsrx_end_ptr, sizeof(int) * mb));
    HPCC_CHECK(hcMalloc((void **)&d_bsr_col_ind, sizeof(int) * nnzb));
    HPCC_CHECK(hcMalloc((void **)&d_mask_ptr, sizeof(int) * mask_size));
    HPCC_CHECK(hcMalloc((void **)&d_bsr_val, sizeof(float) * (blockDim * blockDim) * nnzb));
    HPCC_CHECK(hcMalloc((void **)&(d_x), col_num * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_y), row_num * sizeof(float)));

    HPCC_CHECK(hcMemcpy(d_bsrx_row_ptr, bsrx_rows.data(), mb * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_bsrx_end_ptr, bsrx_ends.data(), mb * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_bsr_col_ind, bsr_cols.data(), nnzb * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(
        hcMemcpy(d_bsr_val, bsr_vals.data(), nnzb * (blockDim * blockDim) * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_mask_ptr, mask_ptr.data(), mask_size * sizeof(int), hcMemcpyHostToDevice));

    HPCC_CHECK(hcMemcpy(d_x, x.data(), col_num * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_y, y_init.data(), row_num * sizeof(float), hcMemcpyHostToDevice));

    hcsparseHandle_t handle = nullptr;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    hcsparseMatDescr_t bsr_descr;
    HCSP_CHECK(hcsparseCreateMatDescr(&(bsr_descr)));
    HCSP_CHECK(hcsparseSetMatType(bsr_descr, HCSPARSE_MATRIX_TYPE_GENERAL));
    HCSP_CHECK(hcsparseSetMatIndexBase(bsr_descr, HCSPARSE_INDEX_BASE_ZERO));

    // step 4: call bsrxmv kernel api
    HCSP_CHECK(hcsparseSbsrxmv(handle, dir, HCSPARSE_OPERATION_NON_TRANSPOSE, mask_size, mb, nb, nnzb, &alpha,
                               bsr_descr, d_bsr_val, d_mask_ptr, d_bsrx_row_ptr, d_bsrx_end_ptr, d_bsr_col_ind,
                               blockDim, d_x, &beta, d_y));

    // step 5: check results
    HPCC_CHECK(hcMemcpy(y_res.data(), d_y, row_num * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(y_golden, y_res);
    printf("Relative error of hcsparse bsr spmv example is: %le\n", eps);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroyMatDescr(bsr_descr));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(d_bsrx_row_ptr));
    HPCC_CHECK(hcFree(d_bsrx_end_ptr));
    HPCC_CHECK(hcFree(d_bsr_col_ind));
    HPCC_CHECK(hcFree(d_mask_ptr));
    HPCC_CHECK(hcFree(d_bsr_val));
    HPCC_CHECK(hcFree(d_x));
    HPCC_CHECK(hcFree(d_y));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
