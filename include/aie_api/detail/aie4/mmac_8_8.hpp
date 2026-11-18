// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMAC_8_8__HPP__
#define __AIE_API_DETAIL_AIE4_MMAC_8_8__HPP__

#include "mmac_common.hpp"

namespace aie::detail {

template <unsigned M>
struct mmul<M, 64, 64, int8, int8, 32> : public mmac_common<M, 64, 64, int8, int8, 32> { using mmac_common<M, 64, 64, int8, int8, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, int8, uint8, 32> : public mmac_common<M, 64, 64, int8, uint8, 32> { using mmac_common<M, 64, 64, int8, uint8, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, uint8, int8, 32> : public mmac_common<M, 64, 64, uint8, int8, 32> { using mmac_common<M, 64, 64, uint8, int8, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, uint8, uint8, 32> : public mmac_common<M, 64, 64, uint8, uint8, 32> { using mmac_common<M, 64, 64, uint8, uint8, 32>::mmac_common; };

#if __AIE_API_FP8_SUPPORT__
template <unsigned M>
struct mmul<M, 64, 64, float8, float8, 32> : public mmac_common<M, 64, 64, float8, float8, 32> { using mmac_common<M, 64, 64, float8, float8, 32>::mmac_common; };
#endif

#if __AIE_API_SMALLFP_SUPPORT__
template <unsigned M>
struct mmul<M, 64, 64, float8, float4, 32> : public mmac_common<M, 64, 64, float8, float4, 32> { using mmac_common<M, 64, 64, float8, float4, 32>::mmac_common; };

template <unsigned M>
struct mmul<M, 64, 64, float8, float6, 32> : public mmac_common<M, 64, 64, float8, float6, 32> { using mmac_common<M, 64, 64, float8, float6, 32>::mmac_common; };
#endif

#if __AIE_API_SMALLINT_SUPPORT__
template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, int8, int1, 32> : public mmac_common<M, K, N, int8, int1, 32> { using mmac_common<M, K, N, int8, int1, 32>::mmac_common; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint8, uint1, 32> : public mmac_common<M, K, N, uint8, uint1, 32> { using mmac_common<M, K, N, uint8, uint1, 32>::mmac_common; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, int8, int2, 32> : public mmac_common<M, K, N, int8, int2, 32> { using mmac_common<M, K, N, int8, int2, 32>::mmac_common; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint8, uint2, 32> : public mmac_common<M, K, N, uint8, uint2, 32> { using mmac_common<M, K, N, uint8, uint2, 32>::mmac_common; };
#endif

}
#endif

