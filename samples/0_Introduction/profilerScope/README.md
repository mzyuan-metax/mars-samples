# profilerScope

## Description

This HPCC Runtime API sample is a very basic sample that limits profiler scope
## Key Concepts

HPCC Runtime API, profiler scope

## HPCC APIs involved

hcProfilerStart, hcProfilerStop, hcMemcpy, hcMalloc, hcFree

## Prerequisites

Download the HPCC driver and SDK, install them for your corresponding platform.

### Environment

Check if the necessary environment variables are properly set. Default installation path is shown as:
```
$ env
$ export HPCC_PATH=/opt/hpcc
$ export PATH=$PATH:${HPCC_PATH}/htgpu_llvm/bin
$ export LD_LIBRARY_PATH=${HPCC_PATH}/lib
$ export HCTX_TARGET_PROFILE_PATH=$(pwd)
```

## Build and Run

### Linux
The Linux samples are built using makefiles. To use the makefiles, change the current directory to the sample directory you wish to build, and run make:
```
$ cd <sample_dir>
$ make
$ make clean
```
### Run
 $ ./profilerScope --profile-from-start

## References (for more details)

