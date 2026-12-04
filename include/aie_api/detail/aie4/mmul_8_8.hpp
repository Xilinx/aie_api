// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMUL_8_8__HPP__
#define __AIE_API_DETAIL_AIE4_MMUL_8_8__HPP__

#include "../vector.hpp"

namespace aie::detail {

template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_8_8;

template <typename TypeA, typename TypeB>
struct mmul_8_8<8, 8, 8, TypeA, TypeB, 32> : public C_block<TypeA, TypeB, 32, 64, 1>
{
    using vector_A_type = vector<TypeA, 64>;
    using vector_B_type = vector<TypeB, 64>;

    using C_block<TypeA, TypeB, 32, 64, 1>::C_block;

    static constexpr void staging_to_matrix()
    {
        if      constexpr (std::is_same_v<TypeB, int8>)  ::staging_to_matrix_m64x64int8();
        else if constexpr (std::is_same_v<TypeB, uint8>) ::staging_to_matrix_m64x64uint8();
    };

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        ::set_staging_8x8_8x8(b.template cast_to<int8>());
        staging_to_matrix();

        this->data = ::mac_8x8_8x8_conf(a.template cast_to<int8>(), this->data, a_sign, b_sign, this->zero);
        this->zero = false;
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        ::set_staging_8x8_8x8(b.template cast_to<int8>());
        staging_to_matrix();

        this->data = ::mac_8x8_8x8_conf(a.template cast_to<int8>(), this->data, a_sign, b_sign, true);
        this->zero = false;
    }
};

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N,  int8,  int8, 32> : public mmul_8_8<M, K, N,  int8,  int8, 32> { using mmul_8_8<M, K, N,  int8,  int8, 32>::mmul_8_8; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint8, uint8, 32> : public mmul_8_8<M, K, N, uint8, uint8, 32> { using mmul_8_8<M, K, N, uint8, uint8, 32>::mmul_8_8; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N,  int8, uint8, 32> : public mmul_8_8<M, K, N,  int8, uint8, 32> { using mmul_8_8<M, K, N, int8,  uint8, 32>::mmul_8_8; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint8, int8, 32>  : public mmul_8_8<M, K, N, uint8,  int8, 32> { using mmul_8_8<M, K, N, uint8,  int8, 32>::mmul_8_8; };

template <unsigned M, unsigned K, unsigned N, unsigned AccumBits>
struct mmul_fp8_fp8;

#if __AIE_API_FP8_SUPPORT__
template <>
struct mmul_fp8_fp8<8, 8, 8, 32> : public C_block<float8, float8, 32, 64, 1>
{
    using vector_A_type = vector<float8, 64>;
    using vector_B_type = vector<float8, 64>;

    using C_block<float8, float8, 32, 64, 1>::C_block;

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
#if !AIE_API_NATIVE || __AIE_API_FP8_8x8x8_NATIVE__
        ::set_staging_8x8_8x8(b);
        ::staging_to_matrix_m64x64float8();
        this->data = ::mac_8x8_8x8_conf(a, this->data, this->zero);
        this->zero = false;
#endif
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
#if !AIE_API_NATIVE || __AIE_API_FP8_8x8x8_NATIVE__
        ::set_staging_8x8_8x8(b);
        ::staging_to_matrix_m64x64float8();
        this->data = ::mul_8x8_8x8(a);
        this->zero = false;
#endif
    }
};

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, float8, float8, 32> : public mmul_fp8_fp8<M, K, N, 32> { using mmul_fp8_fp8<M, K, N, 32>::mmul_fp8_fp8; };
#endif

}
#endif
