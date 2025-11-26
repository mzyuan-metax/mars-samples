# asyncExec - Asynchronous Execution

## Description

This HPCC Runtime API sample is a very basic sample to test the asynchronous execution feature.

## Key Concepts

HPCC Runtime API, Asynchronous Execution

## HPCC APIs involved

hcMallocHost, hcFreeHost, hcMallocAsync, hcFreeAsync, hcMemcpyAsync, hcStreamSynchronize

## Prerequisites

Download the HPCC driver and SDK, install them for your corresponding platform.

### Environment

Check if the necessary environment variables are properly set. Default installation path is shown as:
```
$ env
$ export HPCC_PATH=/opt/hpcc
$ export PATH=${HPCC_PATH}/htgpu_llvm/bin:${HPCC_PATH}/bin:$PATH
$ export LD_LIBRARY_PATH=${HPCC_PATH}/lib
```

## Parameters
you can modify the below parameters in cases:
   - NUM_ELEMENTS: number of elements
   - BLOCK_SIZE: number of threads per block
   - ITERATIONS: number of iterations

## Build and Run

### Linux
The Linux samples are built using makefiles. To use the makefiles, change the current directory to the sample directory you wish to build, and run make:

#### Build
```
$ cd <sample_dir>
$ make clean
$ make
```

#### Run
```
$ cd <sample_dir>
$ make run
```

## References (for more details)

