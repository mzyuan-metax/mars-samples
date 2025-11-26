/**
 * @brief  utility functions used in example
 *
 * @copyright Copyright(c) 2021-2022 Mars Integrated Circuits Co.,Ltd. All rights reserved.
 *
 */
#ifndef EXAMPLES_EXAMPLE_UTILS_HPP_
#define EXAMPLES_EXAMPLE_UTILS_HPP_

#include <hcr/hc_runtime.h>

#include <cmath>
#include <iostream>
#include <vector>

#include <common/hcComplex.h>
#include "hcsparse.h"

#define MIN_BUFFER_SIZE (long unsigned int)8

static constexpr float protect_eps = 1e-6;

#define HPCC_CHECK(stat)                                                        \
    {                                                                           \
        if (stat != hcSuccess) {                                                \
            std::cerr << "Error: HPCC error in line " << __LINE__ << std::endl; \
            return -1;                                                          \
        }                                                                       \
    }

#define HCSP_CHECK(stat)                                                            \
    {                                                                               \
        if (stat != HCSPARSE_STATUS_SUCCESS) {                                      \
            std::cerr << "Error: hcSPARSE error in line " << __LINE__ << std::endl; \
            return -1;                                                              \
        }                                                                           \
    }

template <typename T>
double Norm2(T val) {
    if constexpr (std::is_same_v<hcComplex, T> || std::is_same_v<hcDoubleComplex, T>) {
        return (val.x * val.x) + (val.y * val.y);
    } else {
        return val * val;
    }
}

int AbsoluteError(const std::vector<int> &y_golden, const std::vector<int> &y_res) {
    int abs_err = 0;
    for (int i = 0; i < y_res.size(); ++i) {
        int32_t tmp = y_golden[i] - y_res[i];
        abs_err += (tmp >= 0) ? tmp : (-tmp);
    }
    return abs_err;
}

float RelativeError(const std::vector<float> &y_golden, const std::vector<float> &y_res) {
    float norm2 = 0.f;
    for (int i = 0; i < y_golden.size(); ++i) {
        norm2 += Norm2(y_golden[i]);
    }

    float rel_error = 0;
    for (int i = 0; i < y_res.size(); ++i) {
        rel_error += Norm2(y_golden[i] - y_res[i]);
    }
    return (std::sqrt(rel_error / (norm2 + protect_eps)));
}

float RelativeError(float y_golden, float y_res) {
    return (std::abs(y_golden - y_res) / (std::abs(y_golden) + protect_eps));
}

float RelativeError(hcComplex y_golden, hcComplex y_res) {
    hcComplex err;
    err.x = y_golden.x - y_res.x;
    err.x = y_golden.y - y_res.y;
    return (hcCabsf(err) / (hcCabsf(y_golden) + protect_eps));
}

#endif  // EXAMPLES_EXAMPLE_UTILS_HPP_
