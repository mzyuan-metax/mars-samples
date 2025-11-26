# pinnedMemory - Pinned Memory

## Description

This HPCC Runtime API sample is a very basic sample that implements pinned memory copy

## Key Concepts

HPCC Runtime API, pinned memory

## HPCC APIs involved

hcMallocHost, hcMalloc, hcMemcpy, hcMemcpyAsync, hcDeviceSynchronize, hcFreeHost, hcFree

## Prerequisites

Download the HPCC driver and SDK, install them for your corresponding platform.

### Environment

Check if the necessary environment variables are properly set. Default installation path is shown as:
```
$ env
$ export HPCC_PATH=/opt/hpcc
$ export PATH=$PATH:${HPCC_PATH}/htgpu_llvm/bin
$ export LD_LIBRARY_PATH=${HPCC_PATH}/lib
```

## parameters
    you can modify the below parameters in cases:
    DATA_SIZE: data size need to transfer

## Build and Run

### Linux
The Linux samples are built using makefiles. To use the makefiles, change the current directory to the sample directory you wish to build, and run make:
```
$ cd <sample_dir>
$ make
$ make clean
```
### Run
 $ ./pinnedMemory

## References (for more details)

