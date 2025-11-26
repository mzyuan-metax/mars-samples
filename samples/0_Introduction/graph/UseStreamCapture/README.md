# UseStreamCapture

## Description

This example of the HPCC runtime API is a very basic example of using Graph

## Key Concepts

HPCC Runtime API, Graph

## HPCC APIs involved

hcGetDeviceProperties,hcMalloc,hcStreamCreate,hcGraphGetNodes,hcGraphInstantiate,hcGraphLaunch,hcStreamSynchronize,hcGraphExecDestroy,hcGraphDestroy,hcStreamDestroy,hcFree,hcStreamBeginCapture,hcMemcpyAsync,hcStreamEndCapture,hcEventCreate,hcEventRecord,hcStreamWaitEvent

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

## Build and Run

### Linux
The Linux samples are built using makefiles. To use the makefiles, change the current directory to the sample directory you wish to build, and run make:
```
$ cd <sample_dir>
$ make
$ make clean
```
### Run
 $ ./vectorAddGraphOnExistingCode

## References (for more details)

