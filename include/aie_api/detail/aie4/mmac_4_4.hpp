// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMAC_4_4__HPP__
#define __AIE_API_DETAIL_AIE4_MMAC_4_4__HPP__

#include "mmac_common.hpp"

namespace aie::detail {

template <unsigned M>
struct mmul<M, 128, 64,  int4,  int4, 32> : public mmac_common<M, 128, 64,  int4,  int4, 32> { using mmac_common<M, 128, 64,  int4,  int4, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 128, 64,  int4, uint4, 32> : public mmac_common<M, 128, 64,  int4, uint4, 32> { using mmac_common<M, 128, 64,  int4, uint4, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 128, 64, uint4,  int4, 32> : public mmac_common<M, 128, 64, uint4,  int4, 32> { using mmac_common<M, 128, 64, uint4,  int4, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 128, 64, uint4, uint4, 32> : public mmac_common<M, 128, 64, uint4, uint4, 32> { using mmac_common<M, 128, 64, uint4, uint4, 32>::mmac_common; };

#if __AIE_API_SMALLFP_SUPPORT__
template <unsigned M>
struct mmul<M, 64, 64, float4, float4, 32> : public mmac_common<M, 64, 64, float4, float4, 32> { using mmac_common<M, 64, 64, float4, float4, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, float6, float6, 32> : public mmac_common<M, 64, 64, float6, float6, 32> { using mmac_common<M, 64, 64, float6, float6, 32>::mmac_common; };
#endif

}
#endif

