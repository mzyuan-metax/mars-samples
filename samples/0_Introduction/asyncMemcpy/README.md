# asyncMemcpy - Asynchronous Memcpy

## Description

This HPCC Runtime API sample is a very basic sample to test the asynchronous memcpy feature.

## Key Concepts

HPCC Runtime API, Asynchronous Memcpy

## HPCC APIs involved

hcMalloc, hcFree, hcMemcpyAsync, hcStreamSynchronize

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

