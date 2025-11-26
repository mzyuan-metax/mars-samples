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
     *  C1 = alpha * AB + beta * C：
     *      |   1   0   2   3   |
     *  A = |   0   4   0   0   |
     *      |   5   0   6   7   |
     *      |   0   8   0   9   |4x4
     *
     *      |   1   0   0   2   |
     *  B = |   0   3   0   4   |
     *      |   5   6   7   0   |
     *      |   0   8   0   0   |4x4
     *
     *  NOTE: currently hcSparse only support alpha=1 && beta=0
     *  alpha = 1.0
     *  beta  = 0.0
     *  Exact solution:
     *      |   11  36  14  2   |
     *  C = |   0   12  0   16  |
     *      |   35  92  42  10  |
     *      |   0   96  0   32  |4x4
     *
     */

    const int A_num_rows = 4;
    const int A_num_cols = 4;
    const int A_nnz = 9;
    const int B_num_rows = 4;
    const int B_num_cols = 4;
    const int B_nnz = 8;
    const int C_nnz = 12;
    const float alpha = 1.0f;
    const float beta = 0.0f;
    std::vector<int> hA_csrOffsets = {0, 3, 4, 7, 9};
    std::vector<int> hA_columns = {0, 2, 3, 1, 0, 2, 3, 1, 3};
    std::vector<float> hA_values = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f};
    std::vector<int> hB_csrOffsets = {0, 2, 4, 7, 8};
    std::vector<int> hB_columns = {0, 3, 1, 3, 0, 1, 2, 1};
    std::vector<float> hB_values = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};
    std::vector<int> hC_csrOffsets = {0, 4, 6, 10, 12};
    std::vector<int> hC_columns = {0, 1, 2, 3, 1, 3, 0, 1, 2, 3, 1, 3};
    std::vector<float> hC_values = {11.0f, 36.0f, 14.0f, 2.0f, 12.0f, 16.0f, 35.0f, 92.0f, 42.0f, 10.0f, 96.0f, 32.0f};
    hcsparseOperation_t opA = HCSPARSE_OPERATION_NON_TRANSPOSE;
    hcsparseOperation_t opB = HCSPARSE_OPERATION_NON_TRANSPOSE;
    hpccDataType computeType = HPCC_R_32F;

    // Device memory management: Allocate and copy A, B
    int *dA_csrOffsets, *dA_columns, *dB_csrOffsets, *dB_columns, *dC_csrOffsets, *dC_columns;
    float *dA_values, *dB_values, *dC_values;
    HPCC_CHECK(hcMalloc((void **)&dA_csrOffsets, (A_num_rows + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&dA_columns, A_nnz * sizeof(int)))
    HPCC_CHECK(hcMalloc((void **)&dA_values, A_nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&dB_csrOffsets, (B_num_rows + 1) * sizeof(int)));
    HPCC_CHECK(hcMalloc((void **)&dB_columns, B_nnz * sizeof(int)))
    HPCC_CHECK(hcMalloc((void **)&dB_values, B_nnz * sizeof(float)));
    HPCC_CHECK(hcMalloc((void **)&dC_csrOffsets, (A_num_rows + 1) * sizeof(int)));
    HPCC_CHECK(hcMemcpy(dA_csrOffsets, hA_csrOffsets.data(), (A_num_rows + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(dA_columns, hA_columns.data(), A_nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(dA_values, hA_values.data(), A_nnz * sizeof(float), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(dB_csrOffsets, hB_csrOffsets.data(), (B_num_rows + 1) * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(dB_columns, hB_columns.data(), B_nnz * sizeof(int), hcMemcpyHostToDevice));
    HPCC_CHECK(hcMemcpy(dB_values, hB_values.data(), B_nnz * sizeof(float), hcMemcpyHostToDevice));

    // CUSPARSE APIs
    hcsparseHandle_t handle = nullptr;
    hcsparseSpMatDescr_t matA, matB, matC;
    void *dBuffer1 = nullptr, *dBuffer2 = nullptr;
    size_t bufferSize1 = 0, bufferSize2 = 0;
    HCSP_CHECK(hcsparseCreate(&handle));
    HCSP_CHECK(hcsparseCreateCsr(&matA, A_num_rows, A_num_cols, A_nnz, dA_csrOffsets, dA_columns, dA_values,
                                 HCSPARSE_INDEX_32I, HCSPARSE_INDEX_32I, HCSPARSE_INDEX_BASE_ZERO, HPCC_R_32F));
    HCSP_CHECK(hcsparseCreateCsr(&matB, B_num_rows, B_num_cols, B_nnz, dB_csrOffsets, dB_columns, dB_values,
                                 HCSPARSE_INDEX_32I, HCSPARSE_INDEX_32I, HCSPARSE_INDEX_BASE_ZERO, HPCC_R_32F));
    HCSP_CHECK(hcsparseCreateCsr(&matC, A_num_rows, B_num_cols, 0, nullptr, nullptr, nullptr, HCSPARSE_INDEX_32I,
                                 HCSPARSE_INDEX_32I, HCSPARSE_INDEX_BASE_ZERO, HPCC_R_32F));

    // SpGEMM Computation
    hcsparseSpGEMMDescr_t spgemmDesc;
    HCSP_CHECK(hcsparseSpGEMM_createDescr(&spgemmDesc));

    // ask bufferSize1 bytes for external memory
    HCSP_CHECK(hcsparseSpGEMM_workEstimation(handle, opA, opB, &alpha, matA, matB, &beta, matC, computeType,
                                             HCSPARSE_SPGEMM_DEFAULT, spgemmDesc, &bufferSize1, nullptr));
    bufferSize1 = std::max(bufferSize1, MIN_BUFFER_SIZE);
    HPCC_CHECK(hcMalloc((void **)&dBuffer1, bufferSize1));

    HCSP_CHECK(hcsparseSpGEMM_workEstimation(handle, opA, opB, &alpha, matA, matB, &beta, matC, computeType,
                                             HCSPARSE_SPGEMM_DEFAULT, spgemmDesc, &bufferSize1, dBuffer1));
    // inspect the matrices A and B to understand the memory requirement for the next step
    HCSP_CHECK(hcsparseSpGEMM_compute(handle, opA, opB, &alpha, matA, matB, &beta, matC, computeType,
                                      HCSPARSE_SPGEMM_DEFAULT, spgemmDesc, &bufferSize2, nullptr));
    bufferSize2 = std::max(bufferSize2, MIN_BUFFER_SIZE);
    HPCC_CHECK(hcMalloc((void **)&dBuffer2, bufferSize2));

    HCSP_CHECK(hcsparseSpGEMM_compute(handle, opA, opB, &alpha, matA, matB, &beta, matC, computeType,
                                      HCSPARSE_SPGEMM_DEFAULT, spgemmDesc, &bufferSize2, dBuffer2));

    int64_t C_num_rows1, C_num_cols1, C_nnz1;
    HCSP_CHECK(hcsparseSpMatGetSize(matC, &C_num_rows1, &C_num_cols1, &C_nnz1));

    HPCC_CHECK(hcMalloc((void **)&dC_columns, C_nnz1 * sizeof(int)))
    HPCC_CHECK(hcMalloc((void **)&dC_values, C_nnz1 * sizeof(float)));

    HCSP_CHECK(hcsparseCsrSetPointers(matC, dC_csrOffsets, dC_columns, dC_values));

    HCSP_CHECK(hcsparseSpGEMM_copy(handle, opA, opB, &alpha, matA, matB, &beta, matC, computeType,
                                   HCSPARSE_SPGEMM_DEFAULT, spgemmDesc));

    HCSP_CHECK(hcsparseSpGEMM_destroyDescr(spgemmDesc));
    HCSP_CHECK(hcsparseDestroySpMat(matA));
    HCSP_CHECK(hcsparseDestroySpMat(matB));
    HCSP_CHECK(hcsparseDestroySpMat(matC));
    HCSP_CHECK(hcsparseDestroy(handle));

    // device result check
    int hC_csrOffsets_tmp[A_num_rows + 1];
    int hC_columns_tmp[C_nnz];
    float hC_values_tmp[C_nnz];
    HPCC_CHECK(hcMemcpy(hC_csrOffsets_tmp, dC_csrOffsets, (A_num_rows + 1) * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(hC_columns_tmp, dC_columns, C_nnz * sizeof(int), hcMemcpyDeviceToHost));
    HPCC_CHECK(hcMemcpy(hC_values_tmp, dC_values, C_nnz * sizeof(float), hcMemcpyDeviceToHost));
    int correct = 1;
    for (int i = 0; i < A_num_rows + 1; i++) {
        if (hC_csrOffsets_tmp[i] != hC_csrOffsets[i]) {
            correct = 0;
            break;
        }
    }
    for (int i = 0; i < C_nnz; i++) {
        if (hC_columns_tmp[i] != hC_columns[i] || hC_values_tmp[i] != hC_values[i]) {
            correct = 0;
            break;
        }
    }

    // device memory deallocation
    HPCC_CHECK(hcFree(dBuffer1));
    HPCC_CHECK(hcFree(dBuffer2));
    HPCC_CHECK(hcFree(dA_csrOffsets));
    HPCC_CHECK(hcFree(dA_columns));
    HPCC_CHECK(hcFree(dA_values));
    HPCC_CHECK(hcFree(dB_csrOffsets));
    HPCC_CHECK(hcFree(dB_columns));
    HPCC_CHECK(hcFree(dB_values));
    HPCC_CHECK(hcFree(dC_csrOffsets));
    HPCC_CHECK(hcFree(dC_columns));
    HPCC_CHECK(hcFree(dC_values));

    if (correct)
        printf("spgemm_example test PASSED\n");
    else {
        printf("spgemm_example test FAILED: wrong result\n");
        return -1;
    }

    return 0;
}
