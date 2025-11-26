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
     * A ~ L * U
     *
     * Assumption:
     * - matrix A is base-0
     * - matrix L is base-0
     * - matrix L is lower triangular
     * - matrix L has unit diagonal
     * - matrix U is base-0
     * - matrix U is upper triangular
     * - matrix U has non-unit diagonal
     *      |   1                   |
     *      |   2   1               |
     *  L = |   0   0   1           |
     *      |   3   0  -2   1       |
     *      |   0  -4   0   0   1   |
     *
     *      |  -1   0   1   0  -3   |
     *      |       6   0   1   0   |
     *  U = |           3  -2   0   |
     *      |               1  -1   |
     *      |                  -2   |
     *
     *              |  -1   0   1   0  -3   |
     *              |  -2   6   2   1  -6   |
     *  M = L * U = |   0   0   3  -2   0   |
     *              |  -3   0  -3   5 -10   |
     *              |   0  24   0  -4  -2   |
     *
     *  Exact solution stored in csrVal array in the same sparse pattern of matrix A:
     *  csr_vals = {-1, 1, -3, 2, 6, 0, 1, 0, 3, -2, 3, -2, 1, -1, 4, -8, -10}
     */

    // step 1: construct or read sparse matrix from file
    const int row_num = 5;
    const int col_num = 5;
    const int nnz = 17;
    std::vector<int> csr_rows = {0, 3, 8, 10, 14, 17};
    std::vector<int> csr_cols = {0, 2, 4, 0, 1, 2, 3, 4, 2, 3, 0, 2, 3, 4, 1, 3, 4};
    std::vector<float> csr_vals = {-1, 1, -3, -2, 6, 2, 1, -6, 3, -2, -3, -3, 5, -10, 24, -4, -2};
    std::vector<float> csr_vals_res(nnz, 0);
    std::vector<float> csr_vals_golden = {-1, 1, -3, 2, 6, 0, 1, 0, 3, -2, 3, -2, 1, -1, 4, -8, -10};

    // step 2: allocate and initialize device memory
    int *d_csr_rows = nullptr;
    int *d_csr_cols = nullptr;
    float *d_csr_vals = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_csr_rows), (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_cols), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_vals), nnz * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_csr_rows, csr_rows.data(), (row_num + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_cols, csr_cols.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_csr_vals, csr_vals.data(), nnz * sizeof(float), hcMemcpyHostToDevice));

    // step 3: create descriptors and set parameters
    hcsparseHandle_t handle = nullptr;
    hcsparseMatDescr_t descr_M = 0;
    hcsparseCsrilu02Info_t info_M = 0;
    int pBufferSize_M;
    void *pBuffer = 0;
    int structural_zero;
    int numerical_zero;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateMatDescr(&descr_M));
    HCSP_CHECK(hcsparseSetMatIndexBase(descr_M, HCSPARSE_INDEX_BASE_ZERO));
    HCSP_CHECK(hcsparseSetMatType(descr_M, HCSPARSE_MATRIX_TYPE_GENERAL));
    HCSP_CHECK(hcsparseCreateCsrilu02Info(&info_M));

    // step 4: call csrilu02 api to do M = L * U
    HCSP_CHECK(hcsparseScsrilu02_bufferSize(handle, row_num, nnz, descr_M, d_csr_vals, d_csr_rows, d_csr_cols, info_M,
                                            &pBufferSize_M));
    HPCC_CHECK(hcMalloc((void **)&pBuffer, pBufferSize_M));
    HCSP_CHECK(hcsparseScsrilu02_analysis(handle, row_num, nnz, descr_M, d_csr_vals, d_csr_rows, d_csr_cols, info_M,
                                          HCSPARSE_SOLVE_POLICY_NO_LEVEL, pBuffer));
    hcDeviceSynchronize();
    hcsparseStatus_t status = hcsparseXcsrilu02_zeroPivot(handle, info_M, &structural_zero);
    if (HCSPARSE_STATUS_ZERO_PIVOT == status) {
        printf("M(%d,%d) is missing\n", structural_zero, structural_zero);
    }
    HCSP_CHECK(hcsparseScsrilu02(handle, row_num, nnz, descr_M, d_csr_vals, d_csr_rows, d_csr_cols, info_M,
                                 HCSPARSE_SOLVE_POLICY_NO_LEVEL, pBuffer));
    hcDeviceSynchronize();
    status = hcsparseXcsrilu02_zeroPivot(handle, info_M, &numerical_zero);
    if (HCSPARSE_STATUS_ZERO_PIVOT == status) {
        printf("U(%d,%d) is zero\n", numerical_zero, numerical_zero);
    }

    // step 5: check results
    HPCC_CHECK(hcMemcpy(csr_vals_res.data(), d_csr_vals, nnz * sizeof(float), hcMemcpyDeviceToHost));
    double eps = RelativeError(csr_vals_res, csr_vals_golden);
    printf("Relative error of hcsparse csr ilu0 example is: %le\n", eps);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroyMatDescr(descr_M));
    HCSP_CHECK(hcsparseDestroyCsrilu02Info(info_M));
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(pBuffer));
    HPCC_CHECK(hcFree(d_csr_rows));
    HPCC_CHECK(hcFree(d_csr_cols));
    HPCC_CHECK(hcFree(d_csr_vals));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
