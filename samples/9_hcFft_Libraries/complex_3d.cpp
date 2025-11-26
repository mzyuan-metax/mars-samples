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

#include <cassert>
#include <complex>
#include <iostream>
#include <vector>
#include <random>
#include <hc_runtime.h>
#include "hcfft.h"

#define NX 2
#define NY 2
#define NZ 2
#define BATCH 1
#define NRANK 3

int main(void)
{
    std::cout<<"hcFFT complex 3d FFT example\n";
    hcfftHandle plan;
    hcError_t err;
    int n[NRANK] = {NX, NY, NZ};
    // Initialize data on the host:
    std::vector<std::complex<float>>data(NX*NY*NZ*BATCH);
    std::vector<std::complex<float>>outData(NX*NY*NZ*BATCH);
    std::cout<<"intput array: \n";
    for(int b=0;b<BATCH;b++)
    {
        for(int n=0;n<NX;n++)
        {
            for(int m=0;m<NY;m++)
            {
                for(int k=0;k<NZ;k++)
                {
                    const size_t pos = ((b * NX + n )* NY + m) * NZ + k;
                    const size_t genValue = (n * NY + m) * NZ + k;
                    std::mt19937 gen(genValue);
                    const float  x = (float)gen() / (float)gen.max();
                    const float  y = (float)gen() / (float)gen.max();
                    const std::complex<float> val(x, y);
                    data[pos]=val;
                    std::cout<<data[pos]<<" ";
                }
            } 
        }
    }
    // Create device object and plan:
    hcfftComplex *devPtrData=nullptr;
    err=hcMalloc((void**)&devPtrData, sizeof(hcfftComplex)*NX*NY*NZ*BATCH);
    if (err != hcSuccess)
    {
	    fprintf(stderr,"Error: Failed to allocate\n");
	    return EXIT_FAILURE;	
    }
    // Create a 3D FFT plan:
    if (hcfftPlanMany(&plan, NRANK, n, 
				  NULL, 1, 0, // *inembed, istride, idist 
				  NULL, 1, 0, // *onembed, ostride, odist
				  HCFFT_C2C, BATCH) != HCFFT_SUCCESS){
	    fprintf(stderr, "HCFFT error: Plan creation failed");
	    return EXIT_FAILURE;	
    }

    //copy data:
    err=hcMemcpy(devPtrData, data.data(), sizeof(hcfftComplex)*NX*NY*NZ*BATCH, hcMemcpyHostToDevice);
    if (err != hcSuccess)
    {
	    fprintf(stderr,"Error: Failed to copy host to device\n");
	    return EXIT_FAILURE;	
    }
    /* Note:
    *  Identical pointers to input and output arrays implies in-place transformation
    */
   //forward tranform:
    if (hcfftExecC2C(plan, devPtrData, devPtrData, HCFFT_FORWARD) != HCFFT_SUCCESS)
    {
	    fprintf(stderr,"HCFFT error: ExecC2C Forward failed\n");
	    return EXIT_FAILURE;	
    }
    //inverse transform
    if (hcfftExecC2C(plan, devPtrData, devPtrData, HCFFT_INVERSE) != HCFFT_SUCCESS)
    {
	    fprintf(stderr,"HCFFT error: ExecC2C Inverse failed\n");
	    return EXIT_FAILURE;	
    }
    /* 
    *  Results may not be immediately available so block device until all 
    *  tasks have completed
    */
    if (hcDeviceSynchronize() != hcSuccess){
	    fprintf(stderr,"Error: Failed to synchronize\n");
	    return EXIT_FAILURE;	
    }
    err=hcMemcpy(outData.data(), devPtrData, sizeof(hcfftComplex)*NX*NY*NZ*BATCH,hcMemcpyDeviceToHost);
    if (err  != hcSuccess){
	    fprintf(stderr,"Error: Failed to copy device to host\n");
	    return EXIT_FAILURE;	
    }
    const float overN = 1.0f / (NX*NY*NY);
    float       error = 0.0f;
    for(size_t i = 0; i < data.size(); i++)
    {
        float diff = std::max(std::abs(data[i].real() - outData[i].real() * overN),
                              std::abs(data[i].imag() - outData[i].imag() * overN));
        if(diff > error)
        {
            error = diff;
        }
    }
    std::cout<<"\ntranformed back: \n";
    for(size_t i = 0; i < outData.size(); i++)
    {
        std::cout<<outData[i]*overN<<" ";
    }
    std::cout<<"\nMaximum error: "<<error<<std::endl;
    hcfftDestroy(plan);
    hcFree(devPtrData);
}

