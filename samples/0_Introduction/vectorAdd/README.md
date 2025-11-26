# vectorAdd - Vector Addition

## Description

This HPCC Runtime API sample is a very basic sample that implements element by element vector addition.

## Key Concepts

HPCC Runtime API, Vector Addition

## HPCC APIs involved

hcFree, hcMalloc, hcGetLastError, hcMemcpy, hcGetErrorString

## Prerequisites

Download the HPCC driver and SDK, install them for your corresponding platform.

### Environment

Check if the necessary environment variables are properly set. Default installation path is shown as:
```
$ env
$ export HPCC_PATH=/opt/hpcc
$ export PATH=${HPCC_PATH}/htgpu_llvm/bin:${HPCC_PATH}/bin:$PATH
$ export LD_LIBRARY_PATH=${HPCC_PATH}/lib:$LD_LIBRARY_PATH
```
## Build and Run

### Linux
The Linux samples are built using makefiles. To use the makefiles, change the current directory to the sample directory you wish to build, and run make:
```
$ cd <sample_dir>
$ make
$ make run
$ make clean
```

## References (for more details)

