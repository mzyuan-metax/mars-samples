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

#include <cstdint>
#include <vector>

#include "example_utils.hpp"
#include "hcsparse.h"

int main() {
    /*
     *  y = alpha * op(A) dot x + beta * y：
     *
     *      |   1   2   3   4   5   |
     *      |   6   7   8   9   10  |
     *  A = |   -1  -2  -3  -4  -5  |
     *      |   1   1   1   1   1   |
     *
     *  x = |   0   1   0   -1  0  |
     *  y = |   0.5  0   4   2   |
     *  alpha = 0.5
     *  beta  = 2.0
     *  Exact solution:
     *  y = |   0  -1  9  4   |
     */

    // step 1: set input and golden data
    const int m = 4;
    const int n = 5;
    const int lda = 4;
    const float alpha = 0.5f;
    const float beta = 2.0f;
    const int nnz = 2;
    std::vector<int> x_ind = {1, 3};
    std::vector<float> x_val = {1, -1};
    std::vector<float> A = {1, 6, -1, 1, 2, 7, -2, 1, 3, 8, -3, 1, 4, 9, -4, 1, 5, 10, -5, 1};
    std::vector<float> y = {0.5, 0, 4, 2};
    std::vector<float> y_golden = {0, -1, 9, 4};

    // step 2: allocate and initialize device memory
    int *d_x_ind = nullptr;
    float *d_x_val = nullptr;
    float *d_A = nullptr;
    float *d_y = nullptr;
    HPCC_CHECK(hcMalloc((void **)&(d_x_ind), nnz * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&(d_x_val), nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_A), m * n * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&(d_y), m * sizeof(float)));
    HPCC_CHECK(hcMemcpy(d_x_ind, x_ind.data(), nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_x_val, x_val.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_A, A.data(), m * n * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(d_y, y.data(), m * sizeof(float), hcMemcpyHostToDevice));

    // step 3: call kernel api
    hcsparseHandle_t handle = nullptr;
    int buffer_size = 0;
    void *temp_buffer = nullptr;
    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseSgemvi_bufferSize(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, m, n, nnz, &buffer_size));
    buffer_size = std::max(buffer_size, (int)MIN_BUFFER_SIZE);
    HPCC_CHECK(hcMalloc((void **)&(temp_buffer), buffer_size));
    HCSP_CHECK(hcsparseSgemvi(handle, HCSPARSE_OPERATION_NON_TRANSPOSE, m, n, &alpha, d_A, lda, nnz, d_x_val, d_x_ind,
                              &beta, d_y, HCSPARSE_INDEX_BASE_ZERO, temp_buffer));

    // step 4: check results
    HPCC_CHECK(hcMemcpy(y.data(), d_y, m * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(y_golden, y);
    printf("Relative error of hcsparse gemvi example is: %le\n", eps);

    // step 5: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HPCC_CHECK(hcFree(d_x_ind));
    HPCC_CHECK(hcFree(d_x_val));
    HPCC_CHECK(hcFree(d_A));
    HPCC_CHECK(hcFree(d_y));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
