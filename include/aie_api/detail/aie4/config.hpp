// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_CONFIG__HPP__
#define __AIE_API_DETAIL_AIE4_CONFIG__HPP__

#define AIE_API_PLATFORM_VERSION 200
#define AIE_API_ML_VERSION       210
#define AIE_API_MATH_VERSION     0

#define __AIE_API_REGISTER_ATTR_DEFINED__     0

#define __AIE_API_COMPR_CONST_PTR__           0

#define __AIE_API_EMULATED_MUL_INTRINSICS__   0

#define __AIE_API_MUL_CONJUGATE_32BIT_INTRINSICS__ 0

#define __AIE_API_FP32_EMULATION__            0

#define __AIE_API_FP32_SUPPORT__              1

// Scalar _tanh / _exp2_bf20 NLF intrinsics were added to the AIE4 core model in r1p1
#define __AIE_API_SCALAR_TANH_EXP2_SUPPORT__  (__AIE_MODEL_VERSION__ >= 10100)

#define __AIE_API_HAS_EXTRACT_V64BFP16__      0

#define __AIE_API_HAS_32B_MUL__               0

#define __AIE_API_HAS_128_FIFO_POP_ADDR___    0

#define __AIE_API_HAS_COMPLEX_BFLOAT16_FIFO__ 0

#define __AIE_API_CONSTEXPR_BFLOAT16__        1

#define __AIE_API_COMPLEX_FP32_EMULATION__    0

#define __AIE_API_FP16_SUPPORT__              1

#define __AIE_API_MIXED_BF16_FP16_SUPPORT__   1

#define __AIE_API_FP8_SUPPORT__               1

#define __AIE_API_FP8_ELEM_INSERT__           (__AIE_MODEL_VERSION__ >= 3000)

#define __AIE_API_CBF16_SUPPORT__             0

#define __AIE_API_1024B_VECTOR_BACKEND__      1

#define __AIE_API_MUL_LANE_MATCH__            (__AIE_MODEL_VERSION__ >= 4300)

#define __AIE_API_CINT_SUPPORT__              0

#define __AIE_API_CFP32_SUPPORT__             0

#define __AIE_API_FP8_8x8x8_NATIVE__          (__AIE_MODEL_VERSION__ >= 4400)

#define __AIE_API_NATIVE_FP_BCAST_MULS__      (__AIE_MODEL_VERSION__ >  4600)

#define __AIE_API_SMALLINT_SUPPORT__          (__AIE_MODEL_VERSION__ >= 4700)

#define __AIE_API_SMALLFP_SUPPORT__           (__AIE_MODEL_VERSION__ >= 4800 && __AIE_ARCH__ == 42)

#define __AIE_API_USE_UPS_TO__                0
#define __AIE_API_USE_SRS_TO__                0

#define __AIE_API_MX6_SUPPORT__               (__AIE_ARCH__ == 40)

#define __AIE_API_MXINT_SUPPORT__             (__AIE_ARCH__ == 42)

#define __AIE_API_MXFP_SUPPORT__              (__AIE_ARCH__ == 42)

#define __AIE_API_MXFP4_FULL_INTR_SUPPORT__   (__AIE_API_MXFP_SUPPORT__ && (!AIE_API_NATIVE || __AIE_MODEL_VERSION__ >= 5100))

#define __AIE_API_PARALLEL_STREAMS__          (__AIE_MODEL_VERSION__ >= 4900)

#define __AIE_API_PARALLEL_FIFO_STREAMS__     (__AIE_MODEL_VERSION__ >= 5100)

// Override complex support when enabled
#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
#undef __AIE_API_COMPLEX_VECTOR_SUPPORT__
#endif

#ifndef __AIE_API_COMPLEX_VECTOR_SUPPORT__
#define __AIE_API_COMPLEX_VECTOR_SUPPORT__    (__AIE_MODEL_VERSION__ <= 4800)
#endif

#define __AIE_API_FLOAT4_64LANE_STREAM__      0

#define __AIE_API_ROUNDING_SEED__             (__AIE_MODEL_VERSION__ > 5000)

#define __AIE_API_512BIT_BF16_TO_INT16__      (__AIE_MODEL_VERSION__ >= 5100)

#define __AIE_API_NATIVE_MANTISSA_STAGING__   (__AIE_MODEL_VERSION__ >= 10100)

#endif
