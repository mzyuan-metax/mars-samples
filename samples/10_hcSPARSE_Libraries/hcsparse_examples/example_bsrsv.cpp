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
     *  Lower(A) dot y = alpha * x：
     *
     *      |   1   0   2  -3   |
     *  A = |   0   4   0   0   |
     *      |  -5   0   6   7   |
     *      |   0   8   0   9   |4x4
     *
     *  block dim = 2
     *  dir = CUSPARSE_DIRECTION_COLUMN
     *  A_bsr_rows = |   0   2   4   |
     *  bsr_cols = |   0   1   0   1   |
     *  bsr_vals = |   1   0   0   4   2   0   -3   0   -5   0   0   8   6   0   7   9   |
     *
     *  x = |   2  16   26   -4   |
     *  alpha = 0.5
     *
     *  Exact solution:
     *  y = |   1   2   3   -2   |
     */

    // step 1: construct or read sparse matrix from file
    const int row_num = 4;
    const int col_num = 4;
    const int nnzb = 4;
    const float alpha = 0.5f;
    hcsparseDirection_t dir = HCSPARSE_DIRECTION_COLUMN;
    int block_size = 2;
    int mb = (row_num + block_size - 1) / block_size;
    int nb = (col_num + block_size - 1) / block_size;
    std::vector<int> bsr_rows = {0, 2, 4};
    std::vector<int> bsr_cols = {0, 1, 0, 1};
    std::vector<float> bsr_vals = {1, 0, 0, 4, 2, 0, -3, 0, -5, 0, 0, 8, 6, 0, 7, 9};

    // step 2: set input and golden data
    std::vector<float> y_res(col_num, 0);
    std::vector<float> x = {2, 16, 26, -4};
    std::vector<float> y_golden = {1, 2, 3, -2};

    // step 3: allocate and initialize device memory
    int *d_bsr_rows = nullptr;
    int *d_bsr_cols = nullptr;
    float *d_bsr_vals = nullptr;
    float *d_x = nullptr;
    float *d_y = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_bsr_rows), (mb + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_bsr_cols), nnzb * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_bsr_vals), nnzb * block_size * block_size * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_x), col_num * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_y), row_num * sizeof(float)));

    HPCC_CHECK(hcMemcpy(d_bsr_rows, bsr_rows.data(), (mb + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_bsr_cols, bsr_cols.data(), nnzb * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(
        hcMemcpy(d_bsr_vals, bsr_vals.data(), nnzb * block_size * block_size * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_x, x.data(), col_num * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call bsrsv kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseMatDescr_t descr = nullptr;
    hcsparseBsrsv2Info_t info = nullptr;
    void *buffer = nullptr;
    size_t buffer_size;
    int structural_zero;
    int numerical_zero;
    hcsparseStatus_t status;
    const hcsparseSolvePolicy_t policy = HCSPARSE_SOLVE_POLICY_USE_LEVEL;
    const hcsparseOperation_t trans = HCSPARSE_OPERATION_NON_TRANSPOSE;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&descr));
    HCSP_CHECK(hcsparseSetMatIndexBase(descr, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseSetMatFillMode(descr, HCSPARSE_FILL_MODE_LOWER));
    HCSP_CHECK(hcsparseSetMatDiagType(descr, HCSPARSE_DIAG_TYPE_NON_UNIT));
    HCSP_CHECK(hcsparseCreateBsrsv2Info(&info));

    HCSP_CHECK(hcsparseSbsrsv2_bufferSizeExt(handle, dir, trans, mb, nnzb, descr, d_bsr_vals, d_bsr_rows, d_bsr_cols,
                                             block_size, info, &buffer_size));
    HPCC_CHECK(hcMalloc((void **)&buffer, buffer_size));

    HCSP_CHECK(hcsparseSbsrsv2_analysis(handle, dir, trans, mb, nnzb, descr, d_bsr_vals, d_bsr_rows, d_bsr_cols,
                                        block_size, info, policy, buffer));

    status = hcsparseXbsrsv2_zeroPivot(handle, info, &structural_zero);
    if (HCSPARSE_STATUS_ZERO_PIVOT == status) {
        printf("L(%d,%d) is missing\n", structural_zero, structural_zero);
    }

    HCSP_CHECK(hcsparseSbsrsv2_solve(handle, dir, trans, mb, nnzb, &alpha, descr, d_bsr_vals, d_bsr_rows, d_bsr_cols,
                                     block_size, info, d_x, d_y, policy, buffer));
    status = hcsparseXbsrsv2_zeroPivot(handle, info, &numerical_zero);
    if (HCSPARSE_STATUS_ZERO_PIVOT == status) {
        printf("L(%d,%d) is zero\n", numerical_zero, numerical_zero);
    }

    // step 5: check results
    HPCC_CHECK(hcMemcpy(y_res.data(), d_y, row_num * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(y_golden, y_res);
    printf("Relative error of bsr spsv example is: %le\n", eps);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HCSP_CHECK(hcsparseDestroyMatDescr(descr));
    HCSP_CHECK(hcsparseDestroyBsrsv2Info(info));
    HPCC_CHECK(hcFree(d_bsr_rows));
    HPCC_CHECK(hcFree(d_bsr_cols));
    HPCC_CHECK(hcFree(d_bsr_vals));
    HPCC_CHECK(hcFree(d_x));
    HPCC_CHECK(hcFree(d_y));
    HPCC_CHECK(hcFree(buffer));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
