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


// Example 1. Application Using C and hcBLAS: 1-based indexing
// example1.cpp
//-----------------------------------------------------------
#include <math.h>
#include <hc_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include "hcblas.h"
#define M 6
#define N 5
#define IDX2F(i, j, ld) ((((j)-1) * (ld)) + ((i)-1))

static __inline__ void
    modify(hcblasHandle_t handle, float* m, int ldm, int n, int p, int q, float alpha, float beta) {
    hcblasSscal(handle, n - q + 1, &alpha, &m[IDX2F(p, q, ldm)], ldm);
    hcblasSscal(handle, ldm - p + 1, &beta, &m[IDX2F(p, q, ldm)], 1);
}

int main(void) {
    int hcStat;
    hcblasStatus_t stat;
    hcblasHandle_t handle;
    int i, j;
    float* devPtrA;
    float* a = 0;
    a = (float*)malloc(M * N * sizeof(*a));
    if (!a) {
        printf("host memory allocation failed");
        return EXIT_FAILURE;
    }
    for (j = 1; j <= N; j++) {
        for (i = 1; i <= M; i++) {
            a[IDX2F(i, j, M)] = (float)((i - 1) * N + j);
        }
    }
    hcStat = hcMalloc((void**)&devPtrA, M * N * sizeof(*a));
    if (hcStat != 0) {
        printf("device memory allocation failed");
        return EXIT_FAILURE;
    }
    stat = hcblasCreate(&handle);
    if (stat != HCBLAS_STATUS_SUCCESS) {
        printf("HCBLAS initialization failed\n");
        return EXIT_FAILURE;
    }
    stat = hcblasSetMatrix(M, N, sizeof(*a), a, M, devPtrA, M);
    if (stat != HCBLAS_STATUS_SUCCESS) {
        printf("data download failed");
        hcFree(devPtrA);
        hcblasDestroy(handle);
        return EXIT_FAILURE;
    }
    modify(handle, devPtrA, M, N, 2, 3, 16.0f, 12.0f);
    stat = hcblasGetMatrix(M, N, sizeof(*a), devPtrA, M, a, M);
    if (stat != HCBLAS_STATUS_SUCCESS) {
        printf("data upload failed");
        hcFree(devPtrA);
        hcblasDestroy(handle);
        return EXIT_FAILURE;
    }
    hcFree(devPtrA);
    hcblasDestroy(handle);
    for (j = 1; j <= N; j++) {
        for (i = 1; i <= M; i++) {
            printf("%7.0f", a[IDX2F(i, j, M)]);
        }
        printf("\n");
    }
    free(a);
    return 0;
}