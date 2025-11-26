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
     *      |   1   0   2   -3  0   |
     *      |   0   4   0   0   1   |
     *  A = |   5   0   6   7   0   |
     *      |   0   8   0   9   0   |
     *
     *  x = |   1   2   3   -2  -1  |
     *  y = |   0.5 0   4   2   |
     *  alpha = 0.5
     *  beta  = 2.0
     *  Exact solution:
     *  y = |   7.5 3.5 12.5 3  |
     */

    // step 1: construct or read csr matrix from file
    // row major csr sparse matrix, row and column index base is 0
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

    // step 3: allocate and initialize device memory
    int *d_csr_rows = nullptr;
    int *d_csr_cols = nullptr;
    float *d_csr_vals = nullptr;
    float *d_x = nullptr;
    float *d_y = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_csr_rows), (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_cols), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_vals), nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_x), col_num * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_y), row_num * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_csr_rows, csr_rows.data(), (row_num + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_cols, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_vals, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_x, x.data(), col_num * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_y, y_init.data(), row_num * sizeof(float), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseSpMatDescr_t desc_matA;
    hcsparseDnVecDescr_t desc_x, desc_y;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateCsr(&desc_matA, row_num, col_num, nnz, d_csr_rows, d_csr_cols, d_csr_vals,
                                 HCSPARSE_INDEX_32I, HCSPARSE_INDEX_32I, HCSPARSE_INDEX_BASE_ZERO, HPCC_R_32F));
    HCSP_CHECK(hcsparseCreateDnVec(&desc_x, col_num, d_x, HPCC_R_32F));
    HCSP_CHECK(hcsparseCreateDnVec(&desc_y, col_num, d_y, HPCC_R_32F));
    size_t hcsp_buffersize;
    HCSP_CHECK(hcsparseSpMV_bufferSize(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, &alpha, desc_matA, desc_x, &beta,
                                       desc_y, HPCC_R_32F, HCSPARSE_MV_ALG_DEFAULT, &hcsp_buffersize));
    void *hpcc_buffer;
    hcsp_buffersize = std::max(hcsp_buffersize, MIN_BUFFER_SIZE);
    HPCC_CHECK(hcMalloc(&hpcc_buffer, hcsp_buffersize));
    HCSP_CHECK(hcsparseSpMV(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, &alpha, desc_matA, desc_x, &beta, desc_y,
                            HPCC_R_32F, HCSPARSE_MV_ALG_DEFAULT, hpcc_buffer));
    hcDeviceSynchronize();

    // step 5: check results
    HPCC_CHECK(hcMemcpy(y_res.data(), d_y, row_num * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(y_golden, y_res);
    printf("Relative error of hcsparse csr spmv example is: %le\n", eps);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroySpMat(desc_matA));
    HCSP_CHECK(hcsparseDestroyDnVec(desc_x));
    HCSP_CHECK(hcsparseDestroyDnVec(desc_y));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(hpcc_buffer));
    HPCC_CHECK(hcFree(d_csr_rows));
    HPCC_CHECK(hcFree(d_csr_cols));
    HPCC_CHECK(hcFree(d_csr_vals));
    HPCC_CHECK(hcFree(d_x));
    HPCC_CHECK(hcFree(d_y));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
