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

#include <hc_runtime.h>
#include <iostream>
#include <fstream>
#include "hccl.h"
#include <math.h>
#include <string.h>

#define NUM_STREAMS 2
#define GRID_SIZE 2
#define BLOCK_SIZE 2
#define DATA_TYPE 7

template <typename T>
static void initBuff(int *devs, T **&sendbuff, T **&recvbuff, T **&t, hcStream_t *&s, int ranks,
                     int size)
{
    sendbuff = (T **)malloc(ranks * sizeof(T *));
    recvbuff = (T **)malloc(ranks * sizeof(T *));
    t        = (T **)malloc(ranks * sizeof(T *));
    s        = (hcStream_t *)malloc(ranks * sizeof(hcStream_t));

    for (int i = 0; i < ranks; ++i) {
        /* alloc host input array with ranks */
        t[i] = (T *)malloc(size * sizeof(T));

        /* init device data */
        hcSetDevice(devs[i]);
        hcMalloc((void **)(sendbuff + i), size * sizeof(T));
        hcMalloc((void **)(recvbuff + i), size * sizeof(T));
        hcMemset(sendbuff[i], 0, size * sizeof(T));
        hcMemset(recvbuff[i], 0, size * sizeof(T));

        /* create stream */
        hcStreamCreate(s + i);
    }
}

template <class T>
static void deinitBuff(int *devs, T **&sendbuff, T **&recvbuff, T **&t, hcStream_t *&s, int ranks)
{
    /* free buffers */
    for (int i = 0; i < ranks; ++i) {
        hcSetDevice(devs[i]);
        hcFree(sendbuff[i]);
        hcFree(recvbuff[i]);
        hcStreamDestroy(s[i]);
        free(t[i]);
    }

    free(s);
    free(t);
    free(sendbuff);
    free(recvbuff);
}

template <class T> static int checkValue(T *t, int size, double value)
{
    int ret = 0;

    for (int j = 0; j < size; j++) {
        if (fabs((double)t[j] - value) > 0.000001f) {
            printf("Found wrong value:t[%d]\n", j);
            ret = -1;
            break;
        }
    }

    return ret;
}

hcclDataType_t matchHcclDataType(int value)
{
    hcclDataType_t inputType = hcclNumTypes;
    switch (value) {
    case 0:
        inputType = hcclInt8;
        break;
    case 1:
        inputType = hcclUint8;
        break;
    case 2:
        inputType = hcclInt32;
        break;
    case 3:
        inputType = hcclUint32;
        break;
    case 4:
        inputType = hcclInt64;
        break;
    case 5:
        inputType = hcclUint64;
        break;
    case 6:
        inputType = hcclFloat16;
        break;
    case 7:
        inputType = hcclFloat32;
        break;
    case 8:
        inputType = hcclFloat64;
        break;
    case 9:
        inputType = hcclBfloat16;
        break;
    default:
        break;
    }

    return inputType;
}

template <typename T> __global__ void data_parallel(T *d_A, T *out, int n)
{
    int i = blockDim.x * blockIdx.x + threadIdx.x;
    if (0 == i) {
        *out += n * d_A[0];
    }
}

template <typename T> __global__ void data_parallel_B(T *d_A, T *out)
{
    int i = blockDim.x * blockIdx.x + threadIdx.x;
    atomicAdd(out, d_A[i]);
}

/*
 * Root GPU in data parallel is controller, which split the dataSet and gather compute
 * results to update weight and bias value in pytorch. By the way, Non-root GPUs are in charge
 * of calculating data
 */
template <typename T>
static int testDataParallel(int *devs, hcclComm_t *comms, int ranks, int nstreams, int blockSize,
                            int threadSizePerBlock, hcclDataType_t type)
{
    int ret = 0;
    T **sendbuff;
    T **recvbuff;
    T **srcData;
    T **t;

    T *parameter;
    T **parameter_recv;
    T *d_out_recv;
    T **d_out;

    hcStream_t *s;
    hcStream_t **s_kernel;

    int size = blockSize * threadSizePerBlock;
    /*init device buffer, stream and host buffer, split data to others*/
    initBuff<T>(devs, sendbuff, recvbuff, t, s, ranks, size);

    {
        hcSetDevice(devs[0]);
        srcData = (T **)malloc(ranks * sizeof(T *));
        for (int i = 0; i < ranks; ++i) {
            hcMalloc((void **)(srcData + i), size * sizeof(T));
        }
        /*init data*/
        for (int i = 0; i < ranks; ++i) {
            T tmp = T(i + 1);
            for (int j = 0; j < size; ++j) {
                t[i][j] = tmp;
            }
            hcMemcpy(srcData[i], t[i], size * sizeof(T), hcMemcpyHostToDevice);
        }
    }

    /* device root to all devices*/
    hcclGroupStart();
    for (int i = 0; i < ranks; i++) {
        hcclSend(srcData[i], size, type, i, comms[0], s[0]);
        hcclRecv(recvbuff[i], size, type, 0, comms[i], s[i]);
    }
    hcclGroupEnd();

    /* synchronizing streams */
    for (int i = 0; i < ranks; ++i) {
        hcSetDevice(devs[i]);
        hcStreamSynchronize(s[i]);
    }

    /* forward compute, lunch a compute kernel with devices and streams */
    d_out = (T **)malloc(ranks * sizeof(T *));

    s_kernel = (hcStream_t **)malloc(ranks * sizeof(hcStream_t *));

    for (int i = 0; i < ranks; ++i) {
        hcSetDevice(devs[i]);
        s_kernel[i] = (hcStream_t *)malloc(nstreams * sizeof(hcStream_t));

        hcMalloc((void **)&d_out[i], sizeof(T));
        hcMemset(d_out[i], 0, sizeof(T));

        int blockSize  = size / (nstreams * threadSizePerBlock);
        int threadSize = threadSizePerBlock;

        for (int j = 0; j < nstreams; ++j) {
            hcStreamCreate(s_kernel[i] + j);
            data_parallel<T><<<blockSize, threadSize, 0, s_kernel[i][j]>>>(
                recvbuff[i] + j * (size / nstreams), d_out[i], size / nstreams);
            hcStreamSynchronize(s_kernel[i][j]);
        }
    }

    /*gather results*/
    do {
        hcSetDevice(devs[0]);
        hcMalloc((void **)&d_out_recv, ranks * sizeof(T));
        hcMemset(d_out_recv, 0, ranks * sizeof(T));

        /* all devices to root device */
        hcclGroupStart();
        for (int i = 0; i < ranks; i++) {
            hcclSend(d_out[i], 1, type, 0, comms[i], s[i]);
            hcclRecv(d_out_recv + i, 1, type, i, comms[0], s[0]);
        }
        hcclGroupEnd();

        /* synchronizing streams */
        for (int i = 0; i < ranks; ++i) {
            hcSetDevice(devs[i]);
            hcStreamSynchronize(s[i]);
        }
    } while (0);

    /*update parameter */

    do {
        hcSetDevice(devs[0]);
        hcMalloc((void **)&parameter, sizeof(T));
        hcMemset(parameter, 0, sizeof(T));

        data_parallel_B<T><<<1, ranks, 0, s[0]>>>(d_out_recv, parameter);
        hcStreamSynchronize(s[0]);
    } while (0);

    /* broadcast to others*/
    parameter_recv = (T **)malloc(ranks * sizeof(T *));
    hcclGroupStart();
    for (int i = 0; i < ranks; ++i) {
        hcSetDevice(devs[i]);
        hcMalloc((void **)(parameter_recv + i), sizeof(T));
        hcMemset(parameter_recv[i], 0, sizeof(T));
        hcclBroadcast((const void *)parameter, (void *)parameter_recv[i], 1, type, 0, comms[i],
                      s[i]);
    }
    hcclGroupEnd();
    /* synchronizing streams to wait for completion of hccl operation */
    for (int i = 0; i < ranks; ++i) {
        hcSetDevice(devs[i]);
        hcStreamSynchronize(s[i]);
    }

    T check = 0;
    for (int i = 1; i <= ranks; ++i) {
        check += i * size;
    }

    T **parameter_recv_h = (T **)malloc(ranks * sizeof(T *));
    for (int i = 0; i < ranks; ++i) {
        hcSetDevice(devs[i]);
        parameter_recv_h[i] = (T *)malloc(sizeof(T));
        memset(parameter_recv_h[i], 0, sizeof(T));
        hcMemcpy(parameter_recv_h[i], parameter_recv[i], sizeof(T), hcMemcpyDeviceToHost);
        if (*parameter_recv_h[i] != check) {
            ret = 1;
        }
    }

    /*release*/
    do {
        hcSetDevice(devs[0]);
        for (int i = 0; i < ranks; ++i) {
            hcFree(srcData[i]);
        }
        free(srcData);
        hcFree(d_out_recv);
        hcFree(parameter);
    } while (0);

    for (int i = 0; i < ranks; ++i) {
        hcSetDevice(devs[i]);
        hcFree(d_out[i]);
        hcFree(parameter_recv[i]);
        for (int j = 0; j < nstreams; ++j) {
            hcStreamDestroy(s_kernel[i][j]);
        }
        free(parameter_recv_h[i]);
        free(s_kernel[i]);
    }

    free(parameter_recv_h);
    free(parameter_recv);
    free(s_kernel);
    free(d_out);

    deinitBuff<T>(devs, sendbuff, recvbuff, t, s, ranks);
    return ret;
}

// benchmark for data_parallel
template <typename T> static void BM_data_parallel()
{
    int ndevs              = 0;
    int nstreams           = NUM_STREAMS;
    int blocksPerGrid      = GRID_SIZE;
    int threadsPerBlock    = BLOCK_SIZE;
    int size               = blocksPerGrid * threadsPerBlock;
    int nranks             = 0;
    int ret                = 0;
    int num_gpus           = 0;

    hcGetDeviceCount(&ndevs);
    printf("device count:%d\n", ndevs);
    if (ndevs < 2) {
        printf("This test requires at least two GPUs!\n");
        return;
    }
    nranks = ndevs;
    hcclDataType_t inputType = matchHcclDataType(DATA_TYPE);

    printf("devices: %d, streams: %d, blocksPerGrid: %d, threadsPerBlock: %d, type: %d\n", ndevs, nstreams,
           blocksPerGrid, threadsPerBlock, inputType);

    hcclComm_t *comms = (hcclComm_t *)malloc(nranks * sizeof(hcclComm_t));
    int *devs         = (int *)malloc(nranks * sizeof(int));

    for (int i = 0; i < nranks; i++) {
        devs[i] = i;
    }

    /* init communicators */
    hcclCommInitAll(comms, nranks, devs);

    ret += testDataParallel<T>(devs, comms, nranks, nstreams, blocksPerGrid, threadsPerBlock,
                                inputType);

    /* destory communicators */
    for (int i = 0; i < nranks; ++i) {
        hcclCommDestroy(comms[i]);
    }

    free(comms);
    free(devs);

    if (0 != ret) {
        printf("%s FAILED: %d errors\n", __func__, ret);

    } else {
        printf("%s PASSED!\n", __func__);
    }

}

int main()
{
    BM_data_parallel<float>();
}
