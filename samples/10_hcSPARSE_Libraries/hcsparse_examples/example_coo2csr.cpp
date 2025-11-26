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
     *  A_coo_rows = |   0   0   0   1   1   2   2   2   3   3   |
     *  Exact solution:
     *  A_csr_rows = |   0   3   5   8   10   |
     */

    // step 1: construct, read, or convert coo format to get input matrix
    // row major coo sparse matrix, row and column index base is 0
    const int row_num = 4;
    const int col_num = 5;
    const int nnz = 10;
    std::vector<float> coo_vals = {1, 2, -3, 4, 1, 5, 6, 7, 8, 9};
    std::vector<int> coo_rows = {0, 0, 0, 1, 1, 2, 2, 2, 3, 3};
    std::vector<int> coo_cols = {0, 2, 3, 1, 4, 0, 2, 3, 1, 3};
    std::vector<int> csr_rows(row_num + 1, 0);

    // step 2: set golden data
    std::vector<int> csr_rows_golden = {0, 3, 5, 8, 10};

    // step 3: allocate and initialize device memory
    int *d_coo_rows = nullptr;
    int *d_csr_rows = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_coo_rows), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_csr_rows), (row_num + 1) * sizeof(int)));
    HPCC_CHECK(hcMemcpy(d_coo_rows, coo_rows.data(), nnz * sizeof(int), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseXcoo2csr(handle, d_coo_rows, nnz, row_num, d_csr_rows, HCSPARSE_INDEX_BASE_ZERO));

    // step 5: check results
    HPCC_CHECK(hcMemcpy(csr_rows.data(), d_csr_rows, (row_num + 1) * sizeof(float), hcMemcpyDeviceToHost));
    int abs_err = AbsoluteError(csr_rows_golden, csr_rows);
    printf("Absolute error of coo2csr csr row is: %d\n", abs_err);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(d_coo_rows));
    HPCC_CHECK(hcFree(d_csr_rows));

    if (abs_err > 0) {
        return -1;
    }

    return 0;
}
