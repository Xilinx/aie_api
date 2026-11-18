// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMAC_MX__HPP__
#define __AIE_API_DETAIL_AIE4_MMAC_MX__HPP__

#include "mmac_common.hpp"

namespace aie::detail {

#if __AIE_API_MX6_SUPPORT__
template <unsigned M>
struct mmul<M, 128, 64, mx6, mx6, 32> : public mmac_common<M, 128, 64, mx6, mx6, 32> { using mmac_common<M, 128, 64, mx6, mx6, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 128, 64, mx6b, mx6b, 32> : public mmac_common<M, 128, 64, mx6b, mx6b, 32> { using mmac_common<M, 128, 64, mx6b, mx6b, 32>::mmac_common; };
#endif

#if __AIE_API_MXINT_SUPPORT__
template <unsigned M>
struct mmul<M, 64, 64, mxint8_ebs8, mxint8_ebs8, 32> : public mmac_common<M, 64, 64, mxint8_ebs8, mxint8_ebs8, 32> { using mmac_common<M, 64, 64, mxint8_ebs8, mxint8_ebs8, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, mxint8_ebs16, mxint8_ebs16, 32> : public mmac_common<M, 64, 64, mxint8_ebs16, mxint8_ebs16, 32> { using mmac_common<M, 64, 64, mxint8_ebs16, mxint8_ebs16, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, mxint8_ebs32, mxint8_ebs32, 32> : public mmac_common<M, 64, 64, mxint8_ebs32, mxint8_ebs32, 32> { using mmac_common<M, 64, 64, mxint8_ebs32, mxint8_ebs32, 32>::mmac_common; };

#endif

#if __AIE_API_MXFP_SUPPORT__
template <unsigned M>
struct mmul<M, 64, 64, mxfp4, mxfp4, 32> : public mmac_common<M, 64, 64, mxfp4, mxfp4, 32> { using mmac_common<M, 64, 64, mxfp4, mxfp4, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, mxfp6, mxfp6, 32> : public mmac_common<M, 64, 64, mxfp6, mxfp6, 32> { using mmac_common<M, 64, 64, mxfp6, mxfp6, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, mxfp8, mxfp8, 32> : public mmac_common<M, 64, 64, mxfp8, mxfp8, 32> { using mmac_common<M, 64, 64, mxfp8, mxfp8, 32>::mmac_common; };

#endif

}
#endif

