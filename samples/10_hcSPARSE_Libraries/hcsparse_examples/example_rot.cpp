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
     *  x = |   0   4   0   0   1   |
     *  y = |   1   2   3   4   5   |
     *  c_coeff = 0.8
     *  s_coeff = 0.6
     *  Exact solution:
     *  x = |   0    4.4   0   0   3.8   |
     *  y = |   1   -0.8   3   4   3.4   |
     */

    // step 1: construct or read sparse vector
    const int nnz = 2;
    const int size = 5;
    const float c_coeff = 0.8;
    const float s_coeff = 0.6;
    std::vector<int> x_ind = {1, 4};
    std::vector<float> x_val = {4, 1};

    // step 2: set input and golden data
    std::vector<float> y = {1, 2, 3, 4, 5};
    std::vector<float> x_val_golden = {4.4, 3.8};
    std::vector<float> y_golden = {1, -0.8, 3, 4, 3.4};

    // step 3: allocate and initialize device memory
    float *y_device;
    float *x_val_device;
    int *x_ind_device;
    HPCC_CHECK(hcMalloc(&y_device, size * sizeof(float)));
    HPCC_CHECK(hcMalloc(&x_val_device, nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc(&x_ind_device, nnz * sizeof(int)));
    HPCC_CHECK(hcMemcpy(y_device, y.data(), size * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(x_val_device, x_val.data(), nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(x_ind_device, x_ind.data(), nnz * sizeof(int), hcMemcpyHostToDevice));

    // step 4: call kernel api
    hcsparseHandle_t handle = nullptr;
    hcsparseSpVecDescr_t vec_x;
    hcsparseDnVecDescr_t vec_y;

    HCSP_CHECK(hcsparseCreate(&(handle)));
    HCSP_CHECK(hcsparseCreateSpVec(&vec_x, size, nnz, x_ind_device, x_val_device, HCSPARSE_INDEX_32I,
                                   HCSPARSE_INDEX_BASE_ZERO, HPCC_R_32F));
    HCSP_CHECK(hcsparseCreateDnVec(&vec_y, size, y_device, HPCC_R_32F));
    HCSP_CHECK(hcsparseRot(handle, &c_coeff, &s_coeff, vec_x, vec_y));

    // step 5: check results
    HPCC_CHECK(hcMemcpy(x_val.data(), x_val_device, nnz * sizeof(float), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(y.data(), y_device, size * sizeof(float), hcMemcpyDeviceToHost));
    float eps = RelativeError(x_val_golden, x_val) + RelativeError(y_golden, y);
    printf("Relative error of hcsparse rot example is: %le\n", eps);

    // step 6: release device resources
    HCSP_CHECK(hcsparseDestroy(handle));
    HCSP_CHECK(hcsparseDestroySpVec(vec_x));
    HCSP_CHECK(hcsparseDestroyDnVec(vec_y));
    HPCC_CHECK(hcFree(y_device));
    HPCC_CHECK(hcFree(x_val_device));
    HPCC_CHECK(hcFree(x_ind_device));

    if (eps > 1e-6) {
        return -1;
    }

    return 0;
}
