# simpleIPC

## Description

This HPCC Runtime API sample is a very basic sample that demonstrates Inter Process Communication with one process per GPU for computation.

## Key Concepts

HPCC Runtime API, Peer to Peer, InterProcess Communication

## HPCC APIs involved

hcSetDevice, hcIpcCloseMemHandle, hcEventDestroy, hcGetDeviceCount, hcMemcpyAsync, hcDeviceCanAccessPeer, hcStreamCreateWithFlags, hcStreamDestroy, hcGetLastError, hcIpcOpenEventHandle, hcIpcOpenMemHandle, hcIpcGetEventHandle, hcStreamWaitEvent, hcEventCreate, hcFree, hcEventSynchronize, hcEventRecord, hcIpcGetMemHandle, hcStreamSynchronize, hcDeviceEnablePeerAccess, hcMalloc, hcOccupancyMaxActiveBlocksPerMultiprocessor, hcGetDeviceProperties

## Prerequisites

Download the HPCC driver and SDK, install them for your corresponding platform.

### Environment

Check if the necessary environment variables are properly set. Default installation path is shown as:
```
$ env
$ export HPCC_PATH=/opt/hpcc
$ export PATH=$PATH:${HPCC_PATH}/htgpu_llvm/bin
$ export PATH=$PATH:${HPCC_PATH}/bin 
$ export LD_LIBRARY_PATH=${HPCC_PATH}/lib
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

