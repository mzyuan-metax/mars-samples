# 0. Introduction

### [asyncExec]
This sample demonstrates iterative vector addition using HPCC async operations. Asynchronous memory operations with hcMallocAsync/hcFreeAsync, all asynchronous tasks are synchronized via hcStreamSynchronize at completion.

### [asyncMemcpy]
This example demonstrates how to use hcMemcpyAsync for asynchronous data transfer between host (CPU) and device (GPU).

### [asyncMemset]
This sample demonstrates how to use HPCC hcMemsetAsync for asynchronous device memory initialization. Concurrently filling different memory regions with data validation.

### [dynamicParallelism]
This sample demonstrates HPCC dynamic parallelism. Parent kernel (dynamic_parallelism_kernel) launching a child kernel (partial_sum). Child kernel computing partial sums of an input array.

### [seGraphApi]
This example demonstrates how to optimize 1D computations (e.g., vector addition) using HPCC Graph API by predefining an execution graph (hcGraph_t).

### [UseStreamCapture]
This example demonstrates how to dynamically construct an execution graph (HPCC Graph) for vector addition using HPCC stream capture technology. The code automatically converts asynchronous operations (memory copies and kernel launches) into graph nodes via hcStreamBeginCapture and hcStreamEndCapture.

### [pinnedMemory]
This example demonstrates basic usage of hcMallocHost and does not include performance comparisons with standard malloc.

### [profilerScope]
This example demonstrates how to use the HPCC profiler(hcProfilerStart /hcProfilerStop) for kernel performance analysis. Compare kernel execution with and without profiling.

### [sharedMemory]
This example demonstrates how to optimize matrix multiplication using HPCC shared memory, implementing tiled matrix computation through shared memory blocks (__shared__ float As/Bs).

### [simpleIPC]
This example demonstrates multi-GPU computation using Inter-Process Communication (IPC) with one process per GPU. It shows how to share memory and events between processes working with different GPUs.

### [simpleMultiGpusProcess]
This example demonstrates multi-GPU data parallelism using streams and MPI for distributed computation. It implements a vector addition benchmark across multiple devices with concurrent execution.

### [singleProcessMultiGpus]
This example demonstrates single-process multi-GPU computation using hccl library for GPU-to-GPU communication.

### [soma]
This example demonstrates a vector addition implementation with memory pool support, utilizing the Stream-Ordered Memory Allocator for device memory management.

### [unifiedMemory]
This sample demonstrates the HPCC unified memory management through hcMallocManaged. The implementation showcases a unified memory space that is simultaneously accessible by both CPU and GPU.

### [vectorAdd]
This example demonstrates how to implement a simple vector addition kernel in HPCC, computing the element-wise sum of two arrays (A + B = C). 

### [vectorAdd_hcrtc]
This example demonstrates a complete implementation of bitcode-module-based vector addition. The code illustrates dynamic kernel module management through hcModule functions, and flexible kernel launching via hcModuleLaunchKernel with configurable grid/block dimensions.
