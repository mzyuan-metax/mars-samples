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

#ifndef __HELPER_HPCC_H_
#define __HELPER_HPCC_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <helper_string.h>

/* NOTE: HPCC runtime error messages */
#ifdef __INCLUDE_HC_RUNTIME_H__
static const char *__hcGetErrorName(hcError_t error)
{
    return hcGetErrorName(error);
}
#endif

/* HCFFT ERROR */
#ifdef HCFFT_H_
static const char *__hcGetErrorName(hcfftResult error)
{
    switch (error)
    {
    case HCFFT_SUCCESS:
        return "HCFFT_SUCCESS";
    case HCFFT_INVALID_PLAN:
        return "HCFFT_INVALID_PLAN";

    case HCFFT_ALLOC_FAILED:
        return "HCFFT_ALLOC_FAILED";

    case HCFFT_INVALID_TYPE:
        return "HCFFT_INVALID_TYPE";

    case HCFFT_INVALID_VALUE:
        return "HCFFT_INVALID_VALUE";

    case HCFFT_INTERNAL_ERROR:
        return "HCFFT_INTERNAL_ERROR";

    case HCFFT_EXEC_FAILED:
        return "HCFFT_EXEC_FAILED";

    case HCFFT_SETUP_FAILED:
        return "HCFFT_SETUP_FAILED";

    case HCFFT_INVALID_SIZE:
        return "HCFFT_INVALID_SIZE";

    case HCFFT_UNALIGNED_DATA:
        return "HCFFT_UNALIGNED_DATA";

    case HCFFT_INCOMPLETE_PARAMETER_LIST:
        return "HCFFT_INCOMPLETE_PARAMETER_LIST";

    case HCFFT_INVALID_DEVICE:
        return "HCFFT_INVALID_DEVICE";

    case HCFFT_PARSE_ERROR:
        return "HCFFT_PARSE_ERROR";

    case HCFFT_NO_WORKSPACE:
        return "HCFFT_NO_WORKSPACE";

    case HCFFT_NOT_IMPLEMENTED:
        return "HCFFT_NOT_IMPLEMENTED";

    case HCFFT_LICENSE_ERROR:
        return "HCFFT_LICENSE_ERROR";

    case HCFFT_NOT_SUPPORTED:
        return "HCFFT_NOT_SUPPORTED";
    }

    return "<unknown>";
}
#endif

/* HCBLAS ERROR */
#ifdef HCBLAS_HCBLAS_H_
static const char *__hcGetErrorName(hcblasStatus_t error)
{
    switch (error)
    {
    case HCBLAS_STATUS_SUCCESS:
        return "HCBLAS_STATUS_SUCCESS";

    case HCBLAS_STATUS_NOT_INITIALIZED:
        return "HCBLAS_STATUS_NOT_INITIALIZED";

    case HCBLAS_STATUS_ALLOC_FAILED:
        return "HCBLAS_STATUS_ALLOC_FAILED";

    case HCBLAS_STATUS_INVALID_VALUE:
        return "HCBLAS_STATUS_INVALID_VALUE";

    case HCBLAS_STATUS_ARCH_MISMATCH:
        return "HCBLAS_STATUS_ARCH_MISMATCH";

    case HCBLAS_STATUS_MAPPING_ERROR:
        return "HCBLAS_STATUS_MAPPING_ERROR";

    case HCBLAS_STATUS_EXECUTION_FAILED:
        return "HCBLAS_STATUS_EXECUTION_FAILED";

    case HCBLAS_STATUS_INTERNAL_ERROR:
        return "HCBLAS_STATUS_INTERNAL_ERROR";

    case HCBLAS_STATUS_NOT_SUPPORTED:
        return "HCBLAS_STATUS_NOT_SUPPORTED";

    case HCBLAS_STATUS_LICENSE_ERROR:
        return "HCBLAS_STATUS_LICENSE_ERROR";
    }

    return "<unknown>";
}
#endif

/* HCSPARSE ERROR */
#ifdef HCSPARSE_H__
static const char *__hcGetErrorName(hcsparseStatus_t error)
{
    switch (error)
    {
    case HCSPARSE_STATUS_SUCCESS:
        return "HCSPARSE_STATUS_SUCCESS";
    case HCSPARSE_STATUS_NOT_INITIALIZED:
        return "HCSPARSE_STATUS_NOT_INITIALIZED";
    case HCSPARSE_STATUS_ALLOC_FAILED:
        return "HCSPARSE_STATUS_ALLOC_FAILED";
    case HCSPARSE_STATUS_INVALID_VALUE:
        return "HCSPARSE_STATUS_INVALID_VALUE";
    case HCSPARSE_STATUS_ARCH_MISMATCH:
        return "HCSPARSE_STATUS_ARCH_MISMATCH";
    case HCSPARSE_STATUS_MAPPING_ERROR:
        return "HCSPARSE_STATUS_MAPPING_ERROR";
    case HCSPARSE_STATUS_EXECUTION_FAILED:
        return "HCSPARSE_STATUS_EXECUTION_FAILED";
    case HCSPARSE_STATUS_INTERNAL_ERROR:
        return "HCSPARSE_STATUS_INTERNAL_ERROR";
    case HCSPARSE_STATUS_MATRIX_TYPE_NOT_SUPPORTED:
        return "HCSPARSE_STATUS_MATRIX_TYPE_NOT_SUPPORTED";
    case HCSPARSE_STATUS_ZERO_PIVOT:
        return "HCSPARSE_STATUS_ZERO_PIVOT";
    case HCSPARSE_STATUS_NOT_SUPPORTED:
        return "HCSPARSE_STATUS_NOT_SUPPORTED";
    case HCSPARSE_STATUS_INSUFFICIENT_RESOURCES:
        return "HCSPARSE_STATUS_INSUFFICIENT_RESOURCES";
    }
    return "<unknown>";
}
#endif

/* HCRAND ERROR */
#if defined(HCRAND_H_) || defined(HCRAND_KERNEL_H_)
static const char *__hcGetErrorName(hcrandStatus error)
{
    switch (error)
    {
    case HCRAND_STATUS_SUCCESS:
        return "HCRAND_STATUS_SUCCESS";
    case HCRAND_STATUS_VERSION_MISMATCH:
        return "HCRAND_STATUS_VERSION_MISMATCH";
    case HCRAND_STATUS_NOT_INITIALIZED:
        return "HCRAND_STATUS_NOT_INITIALIZED";
    case HCRAND_STATUS_ALLOCATION_FAILED:
        return "HCRAND_STATUS_ALLOCATION_FAILED";
    case HCRAND_STATUS_TYPE_ERROR:
        return "HCRAND_STATUS_TYPE_ERROR";
    case HCRAND_STATUS_OUT_OF_RANGE:
        return "HCRAND_STATUS_OUT_OF_RANGE";
    case HCRAND_STATUS_LENGTH_NOT_MULTIPLE:
        return "HCRAND_STATUS_LENGTH_NOT_MULTIPLE";
    case HCRAND_STATUS_DOUBLE_PRECISION_REQUIRED:
        return "HCRAND_STATUS_DOUBLE_PRECISION_REQUIRED";
    case HCRAND_STATUS_LAUNCH_FAILURE:
        return "HCRAND_STATUS_LAUNCH_FAILURE";
    case HCRAND_STATUS_PREEXISTING_FAILURE:
        return "HCRAND_STATUS_PREEXISTING_FAILURE";
    case HCRAND_STATUS_INITIALIZATION_FAILED:
        return "HCRAND_STATUS_INITIALIZATION_FAILED";
    case HCRAND_STATUS_ARCH_MISMATCH:
        return "HCRAND_STATUS_ARCH_MISMATCH";
    case HCRAND_STATUS_INTERNAL_ERROR:
        return "HCRAND_STATUS_INTERNAL_ERROR";
    case HCRAND_STATUS_NOT_IMPLEMENTED:
        return "HCRAND_STATUS_NOT_IMPLEMENTED";
    }
    return "<unknown>";
}
#endif

/* Output HPCC error strings when a HPCC host call returns an error */
template <typename T>
void __checkHpccErrors(T result, char const *const func, const char *const file, int const line)
{
    if (result)
    {
#if defined(WIN32) || defined(_WIN32) || defined(WIN64) || defined(_WIN64)
        fprintf(stderr, "HPCC error at %s:%d code=%d \"%s\" \n", file, line, static_cast<unsigned int>(result), func);
#else
        fprintf(stderr, "HPCC error at %s:%d code=%d(%s) \"%s\" \n", file, line, static_cast<unsigned int>(result), __hcGetErrorName(result), func);
#endif
        exit(1);
    }
}
#ifndef checkHpccErrors
#define checkHpccErrors(val) __checkHpccErrors(val, #val, __FILE__, __LINE__)
#endif

#define getLastHpccError(msg) __getLastHpccError(msg, __FILE__, __LINE__)
inline void __getLastHpccError(const char *errorMessage, const char *file,
                               const int line)
{
    hcError_t err = hcGetLastError();

    if (hcSuccess != err)
    {
        fprintf(stderr,
                "%s(%i) : getLastHpccError() error :"
                " %s : (%d) %s.\n",
                file, line, errorMessage, static_cast<int>(err),
                hcGetErrorString(err));
        exit(EXIT_FAILURE);
    }
}

/* This will only print the proper error string when calling hcGetLastError
 * but not exit program incase error detected.
 */
#define printLastHpccError(msg) __printLastHpccError(msg, __FILE__, __LINE__)

inline void __printLastHpccError(const char *errorMessage, const char *file,
                                 const int line)
{
    hcError_t err = hcGetLastError();

    if (hcSuccess != err)
    {
        fprintf(stderr,
                "%s(%i) : getLastHpccError() error :"
                " %s : (%d) %s.\n",
                file, line, errorMessage, static_cast<int>(err),
                hcGetErrorString(err));
    }
}

// General GPU Device HPCC Initialization
inline int gpuDeviceInit(int devID) {
  int device_count;
  checkHpccErrors(hcGetDeviceCount(&device_count));

  if (device_count == 0) {
    fprintf(stderr,
            "gpuDeviceInit() HPCC error: "
            "no devices supporting HPCC.\n");
    exit(EXIT_FAILURE);
  }

  if (devID < 0) {
    devID = 0;
  }

  if (devID > device_count - 1) {
    fprintf(stderr, "\n");
    fprintf(stderr, ">> %d HPCC capable GPU device(s) detected. <<\n",
            device_count);
    fprintf(stderr,
            ">> gpuDeviceInit (-device=%d) is not a valid"
            " GPU device. <<\n",
            devID);
    fprintf(stderr, "\n");
    return -devID;
  }

  int computeMode = -1, major = 0, minor = 0;
  checkHpccErrors(hcDeviceGetAttribute(&computeMode, hcDeviceAttributeComputeMode, devID));
  if (computeMode == hcComputeModeProhibited) {
    fprintf(stderr,
            "Error: device is running in <Compute Mode "
            "Prohibited>, no threads can use hcSetDevice().\n");
    return -1;
  }

  checkHpccErrors(hcSetDevice(devID));
  printf("gpuDeviceInit() HPCC Device [%d] \n", devID);
  return devID;
}

// This function returns the best GPU (with maximum GFLOPS)
inline int gpuGetMaxGflopsDeviceId()
{
    int current_device = 0, sm_per_multiproc = 0;
    int max_perf_device = 0;
    int device_count = 0;
    int devices_prohibited = 0;

    uint64_t max_compute_perf = 0;
    checkHpccErrors(hcGetDeviceCount(&device_count));

    if (device_count == 0)
    {
        fprintf(stderr,
                "gpuGetMaxGflopsDeviceId() HPCC error:"
                " no devices supporting HPCC.\n");
        exit(EXIT_FAILURE);
    }

    // Find the best HPCC capable GPU device
    current_device = 0;

    while (current_device < device_count)
    {
        int computeMode = -1;
        checkHpccErrors(hcDeviceGetAttribute(&computeMode, hcDeviceAttributeComputeMode, current_device));

        // If this GPU is not running on Compute Mode prohibited,
        // then we can add it to the list
        if (computeMode != hcComputeModeProhibited)
        {
            max_perf_device = current_device;
            break;
        }
        else
        {
            devices_prohibited++;
        }
        ++current_device;
    }

    if (devices_prohibited == device_count)
    {
        fprintf(stderr,
                "gpuGetMaxGflopsDeviceId() HPCC error:"
                " all devices have compute mode prohibited.\n");
        exit(EXIT_FAILURE);
    }

    return max_perf_device;
}

inline int findHpccDevice(int argc, const char **argv)
{
    int devID = 0;

    // If the command-line has a device number specified, use it
    if (checkCmdLineFlag(argc, argv, "device"))
    {
        devID = getCmdLineArgumentInt(argc, argv, "device=");

        if (devID < 0)
        {
            printf("Invalid command line parameter\n ");
            exit(EXIT_FAILURE);
        }
        else
        {
            devID = gpuDeviceInit(devID);

            if (devID < 0)
            {
                printf("exiting...\n");
                exit(EXIT_FAILURE);
            }
        }
    }
    else
    {
        // Otherwise pick the device with highest Gflops/s
        devID = gpuGetMaxGflopsDeviceId();
        checkHpccErrors(hcSetDevice(devID));
    }

    return devID;
}
/* TODO:hcDeviceGetCount is NOT READY */
inline int findIntegratedGPU(void)
{
    exit(EXIT_FAILURE);
}
/* TODO:hcDeviceGetCount is NOT READY */
inline bool checkHpccCapabilities(int major_version, int minor_version)
{
    (void)major_version;
    (void)minor_version;
    exit(EXIT_FAILURE);
}

#endif /* __HELPER_HPCC_H_ */
