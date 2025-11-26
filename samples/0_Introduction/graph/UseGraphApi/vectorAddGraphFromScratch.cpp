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
#include <stdio.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#define WIDTH 256
#define HEIGHT 1

#define NUM (WIDTH * HEIGHT)

__global__ void vectoradd_float(const float *a, const float *b, float *c, int width, int height)
{

    int x = blockDim.x * blockIdx.x + threadIdx.x;
    int y = blockDim.y * blockIdx.y + threadIdx.y;

    int i = x;
    if (i < (width * height))
    {
        c[i] = a[i] + b[i];
    }
}

int vectoradd_with_graph_api()
{

    float *hostA;
    float *hostB;
    float *hostC;

    float *deviceA;
    float *deviceB;
    float *deviceC;

    int width = WIDTH;
    int height = HEIGHT;

    hcDeviceProp_t devProp;
    hcGetDeviceProperties(&devProp, 0);

    int i;
    int errors;

    hostA = (float *)malloc(NUM * sizeof(float));
    hostB = (float *)malloc(NUM * sizeof(float));
    hostC = (float *)malloc(NUM * sizeof(float));

    // initialize the input data
    for (i = 0; i < NUM; i++)
    {
        hostA[i] = (float)(i + 1);
        hostB[i] = (float)(i + 1) * 100.0f;
    }

    hcMalloc(&deviceA, NUM * sizeof(float));
    hcMalloc(&deviceB, NUM * sizeof(float));
    hcMalloc(&deviceC, NUM * sizeof(float));

    /********************************Create Graph*****************************/
    hcStream_t graphStream;
    hcGraph_t graph;
    std::vector<hcGraphNode_t> nodeDependencies;
    hcGraphNode_t memcpyNode1, memcpyNode2, kernelNode, memcpyNode3, memsetNodeA, memsetNodeB,
        memsetNodeC;
    hcKernelNodeParams kernelNodeParams = {0};
    hcMemsetParams memsetParams = {0};

    hcStreamCreate(&graphStream);
    hcGraphCreate(&graph, 0);

    hcGraphAddMemcpyNode1D(&memcpyNode1, graph, nullptr, 0, deviceA, hostA,
                           sizeof(float) * NUM, hcMemcpyHostToDevice);
    hcGraphAddMemcpyNode1D(&memcpyNode2, graph, nullptr, 0, deviceB, hostB,
                           sizeof(float) * NUM, hcMemcpyHostToDevice);

    // add launch kernel operation
    kernelNodeParams.func = (void *)vectoradd_float;
    kernelNodeParams.gridDim = dim3(1, 1, 1);
    kernelNodeParams.blockDim = dim3(256, 1, 1);
    kernelNodeParams.sharedMemBytes = 0;

    // Note: this place easily meet usage error
    void *kernArgs[5] = {(void *)&deviceA, (void *)&deviceB, (void *)&deviceC, &width, &height};

    kernelNodeParams.kernelParams = (void **)kernArgs;
    kernelNodeParams.extra = NULL;
    nodeDependencies.push_back(memcpyNode1);
    nodeDependencies.push_back(memcpyNode2);
    hcGraphAddKernelNode(&kernelNode, graph, nodeDependencies.data(),
                         nodeDependencies.size(), &kernelNodeParams);
    nodeDependencies.clear();
    nodeDependencies.push_back(kernelNode);

    hcGraphAddMemcpyNode1D(&memcpyNode3, graph, nodeDependencies.data(),
                           nodeDependencies.size(), hostC, deviceC,
                           sizeof(float) * NUM, hcMemcpyDeviceToHost);

    /********************************nodes, level, edge*****************************/
    std::vector<hcGraphNode_t> nodes;
    size_t nodesNumber;
    // get graph nodes number
    hcGraphGetNodes(graph, nullptr, &nodesNumber);
    nodes.reserve(nodesNumber);
    // get graph nodes
    hcGraphGetNodes(graph, nodes.data(), &nodesNumber);
    printf("graph nodes[%zd]: ", nodesNumber);
    for (size_t i = 0; i < nodesNumber; i++)
    {
        printf("%p ", nodes[i]);
    }
    printf("\n");

    /********************************Instantiate Graph Generate Executable
     * Graph*****************************/
    hcGraphExec_t graphExec;
    hcGraphNode_t errorNode;
    char logBuffer[256] = {0};
    hcGraphInstantiate(&graphExec, graph, &errorNode, logBuffer, sizeof(logBuffer));

    /********************************Launch Executable Graph*****************************/
    hcGraphLaunch(graphExec, graphStream);

    hcStreamSynchronize(graphStream);

    /********************************Destroy Executable Graph*****************************/
    hcGraphExecDestroy(graphExec);
    /********************************Destroy Graph*****************************/
    hcGraphDestroy(graph);
    hcStreamDestroy(graphStream);
    // verify the results
    errors = 0;
    for (i = 0; i < NUM; i++)
    {
        if (hostC[i] != (hostA[i] + hostB[i]))
        {
            errors++;
            printf("Error : %d: hostC: %f, hostA+hostB: %f\n", i, hostC[i], hostA[i] + hostB[i]);
            break;
        }
    }
    if (errors != 0)
    {
        printf("FAILED: %d errors\n", errors);
    }
    else
    {
        printf("PASSED!\n");
    }

    hcFree(deviceA);
    hcFree(deviceB);
    hcFree(deviceC);

    free(hostA);
    free(hostB);
    free(hostC);

    return errors;
}

int main()
{
    vectoradd_with_graph_api();
    return 0;
}
