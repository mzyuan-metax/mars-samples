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

#include <math.h>

#include <iostream>
#include <vector>

#include "example_utils.h"  // NOLINT
#include "hcdnn/hcdnn.h"
#include "hcr/hc_runtime.h"

int main(int argc, char **argv) {
    bool default_flag = false;
    if (argc == 1) {
        default_flag = true;
        printf(
            "You choose a default args to run!\n another usage: %s -b [value] -c [value] -h "
            "[value] -w [value] -o [value] -fh "
            "[value] -fw [value] -pad_h [value] -pad_w [value] -alpha [value] -beta [value]\n",
            argv[0]);
    } else {
        for (int i = 0; i < argc; ++i) {
            if (!argv[i]) continue;
            StripArgs(argv[i]);
        }
    }
    // input data param
    uint32_t batch;
    uint32_t in_channel;
    uint32_t data_h;
    uint32_t data_w;

    // input filter param
    uint32_t out_channel;
    uint32_t filter_h;
    uint32_t filter_w;
    float alpha;
    float beta;
    int pad[4];  // top bottom left right
    if (default_flag) {
        // input data param
        batch      = 1;
        in_channel = 4;
        data_h     = 16;
        data_w     = 16;

        // input filter param
        out_channel = 16;
        filter_h    = 5;
        filter_w    = 5;

        // conv param
        alpha = 2.5;
        beta  = 4.0;
        for (int i = 0; i < 4; ++i) {
            pad[i] = 1;
        }

    } else {
        // input data param
        batch      = FindIntArg(argc, argv, "-b", 8);
        in_channel = FindIntArg(argc, argv, "-c", 4);
        data_h     = FindIntArg(argc, argv, "-h", 16);
        data_w     = FindIntArg(argc, argv, "-w", 16);

        // input filter param
        out_channel = FindIntArg(argc, argv, "-o", 16);
        filter_h    = FindIntArg(argc, argv, "-fh", 5);
        filter_w    = FindIntArg(argc, argv, "-fw", 5);
        alpha       = FindFloatArg(argc, argv, "-alpha", 2.5);
        beta        = FindFloatArg(argc, argv, "-beta", 4.0);

        // conv param
        pad[0] = pad[1] = FindIntArg(argc, argv, "-pad_h", 1);
        pad[2] = pad[3] = FindIntArg(argc, argv, "-pad_w", 1);
    }

    std::cout << "batch: " << batch << std::endl;
    std::cout << "in_channel: " << in_channel << std::endl;
    std::cout << "data_h: " << data_h << std::endl;
    std::cout << "data_w: " << data_w << std::endl;
    std::cout << "out_channel: " << out_channel << std::endl;
    std::cout << "filter_h: " << filter_h << std::endl;
    std::cout << "filter_w: " << filter_w << std::endl;
    std::cout << "alpha: " << alpha << std::endl;
    std::cout << "beta: " << beta << std::endl;
    std::cout << "pad_t: " << pad[0] << " pad_b: " << pad[1] << " pad_l: " << pad[2]
              << " pad_r: " << pad[3] << std::endl;
    // other conv param
    hcdnnConvolutionMode_t mode    = HCDNN_CROSS_CORRELATION;
    hcdnnConvolutionFwdAlgo_t algo = HCDNN_CONVOLUTION_FWD_ALGO_FFT_TILING;
    int stride[2]                  = {1, 1};  // only support for above algo
    int dilate[2]                  = {1, 1};  // only support for above algo
    hcdnnDataType_t data_type      = HCDNN_DATA_FLOAT;
    hcdnnMathType_t math_type      = HCDNN_FMA_MATH;

    hcdnnHandle_t handle_conv;
    CHECK_CALL(hcdnnCreate(&handle_conv));

    hcdnnTensorDescriptor_t x_desc;
    hcdnnFilterDescriptor_t w_desc;
    hcdnnTensorDescriptor_t y_desc;
    hcdnnConvolutionDescriptor_t conv_desc;
    CHECK_CALL(hcdnnCreateTensorDescriptor(&x_desc));
    CHECK_CALL(hcdnnCreateFilterDescriptor(&w_desc));
    CHECK_CALL(hcdnnCreateTensorDescriptor(&y_desc));
    CHECK_CALL(hcdnnCreateConvolutionDescriptor(&conv_desc));

    uint32_t padding_w = data_w + pad[2] + pad[3];
    uint32_t padding_h = data_h + pad[0] + pad[1];
    uint32_t out_h     = padding_h - filter_h + 1;
    uint32_t out_w     = padding_w - filter_w + 1;
    hcdnnSetTensor4dDescriptor(x_desc,
                               HCDNN_TENSOR_NCHW,
                               data_type,
                               batch,
                               in_channel,
                               data_h,
                               data_w);
    hcdnnSetFilter4dDescriptor(w_desc,
                               data_type,
                               HCDNN_TENSOR_NCHW,
                               out_channel,
                               in_channel,
                               filter_h,
                               filter_w);
    hcdnnSetTensor4dDescriptor(y_desc,
                               HCDNN_TENSOR_NCHW,
                               data_type,
                               batch,
                               out_channel,
                               out_h,
                               out_w);
    hcdnnSetConvolution2dDescriptor(conv_desc,
                                    pad[1],
                                    pad[2],
                                    stride[0],
                                    stride[1],
                                    dilate[0],
                                    dilate[1],
                                    mode,
                                    data_type);
    hcdnnSetConvolutionMathType(conv_desc, math_type);
    // init input data
    uint32_t input_data_numbers  = batch * in_channel * data_h * data_w;
    uint32_t filter_data_numbers = out_channel * in_channel * filter_h * filter_w;
    uint32_t out_data_numbers    = batch * out_channel * out_h * out_w;
    std::vector<float> x(input_data_numbers);
    std::vector<float> w(filter_data_numbers);
    std::vector<float> y(out_data_numbers);
    for (int i = 0; i < input_data_numbers; ++i) {
        x[i] = std::cos(i) * i;
    }
    for (int i = 0; i < filter_data_numbers; ++i) {
        w[i] = std::sin(i) / 10;
    }
    // priorDstValue
    for (int i = 0; i < out_data_numbers; ++i) {
        y[i] = 10 * std::cos(i + 0.5);
    }
    // alloc x device memory
    void *ptr_x_dev = nullptr;
    CHECK_CALL(hcMalloc(&ptr_x_dev, x.size() * sizeof(float)));
    // copy data to device
    CHECK_CALL(hcMemcpy(ptr_x_dev, x.data(), x.size() * sizeof(float), hcMemcpyHostToDevice));

    // alloc w device memory
    void *ptr_w_dev = nullptr;
    CHECK_CALL(hcMalloc(&ptr_w_dev, w.size() * sizeof(float)));
    // copy data to device
    CHECK_CALL(hcMemcpy(ptr_w_dev, w.data(), w.size() * sizeof(float), hcMemcpyHostToDevice));

    // alloc y device memory
    void *ptr_y_dev = nullptr;
    CHECK_CALL(hcMalloc(&ptr_y_dev, y.size() * sizeof(float)));
    // copy data to device
    CHECK_CALL(hcMemcpy(ptr_y_dev, y.data(), y.size() * sizeof(float), hcMemcpyHostToDevice));

    // check result, calculate cpu result
    uint32_t padding_src_elements = batch * in_channel * padding_h * padding_w;
    std::vector<float> hsrc(padding_src_elements);
    PaddingCPU(hsrc.data(), x.data(), padding_src_elements, pad, data_h, data_w, batch, in_channel);
    std::vector<float> hdst(out_data_numbers);
    FwdConvCpu(hdst.data(),
               hsrc.data(),
               w.data(),
               batch,
               filter_w,
               filter_h,
               padding_w,
               padding_h,
               in_channel,
               out_w,
               out_h,
               out_channel);
    for (int i = 0; i < out_data_numbers; i++) {
        hdst[i] *= alpha;
        hdst[i] += beta * y[i];
    }

    size_t workspace_size = 0;
    CHECK_CALL(hcdnnGetConvolutionForwardWorkspaceSize(handle_conv,
                                                       x_desc,
                                                       w_desc,
                                                       conv_desc,
                                                       y_desc,
                                                       algo,
                                                       &workspace_size));
    // alloc work space device memory
    void *ptr_workspace = nullptr;
    if (workspace_size > 0) {
        CHECK_CALL(hcMalloc(&ptr_workspace, workspace_size));
    }

    // convolution forward
    CHECK_CALL(hcdnnConvolutionForward(handle_conv,
                                       &alpha,
                                       x_desc,
                                       ptr_x_dev,
                                       w_desc,
                                       ptr_w_dev,
                                       conv_desc,
                                       algo,
                                       ptr_workspace,
                                       workspace_size,
                                       &beta,
                                       y_desc,
                                       ptr_y_dev));
    // copy data from device to host
    CHECK_CALL(hcMemcpy(y.data(), ptr_y_dev, y.size() * sizeof(float), hcMemcpyDeviceToHost));
    bool res = Check(hdst.data(), y.data(), out_data_numbers);
    if (res) {
        std::cout << "Accumulative error : test pass!" << std::endl;
    } else {
        std::cout << "Accumulative error : test failure!" << std::endl;
    }
    // final free dev memory
    if (ptr_x_dev) hcFree(ptr_x_dev);
    if (ptr_w_dev) hcFree(ptr_w_dev);
    if (ptr_y_dev) hcFree(ptr_y_dev);
    if (ptr_workspace) hcFree(ptr_workspace);
    if (x_desc) hcdnnDestroyTensorDescriptor(x_desc);
    if (w_desc) hcdnnDestroyFilterDescriptor(w_desc);
    if (y_desc) hcdnnDestroyTensorDescriptor(y_desc);
    if (conv_desc) hcdnnDestroyConvolutionDescriptor(conv_desc);
    if (handle_conv) hcdnnDestroy(handle_conv);
    return 0;
}
