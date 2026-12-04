// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMUL_16_16__HPP__
#define __AIE_API_DETAIL_AIE4_MMUL_16_16__HPP__

#include "../vector.hpp"

namespace aie::detail {

template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_16_16;

template <typename TypeA, typename TypeB>
struct mmul_16_16<8, 2, 8, TypeA, TypeB, 32> : public C_block<TypeA, TypeB, 32, 64, 2>
{
    using vector_A_type = vector<TypeA, 16>;
    using vector_B_type = vector<TypeB, 16>;

    using C_block<TypeA, TypeB, 32, 64, 2>::C_block;

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        auto tmp_a = a.template grow_replicate<32>();
             tmp_a = ::shuffle(tmp_a, T16_8x2);
             tmp_a = ::shuffle(tmp_a, T64_2x4);

        const auto tmp_b_upper = b.template extract<8>(0).template grow_replicate<32>();
        const auto tmp_b_lower = b.template extract<8>(1).template grow_replicate<32>();

        this->data[0] = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(0).template grow_replicate<32>(), T16_8x4), a_sign,
                                                     tmp_b_upper,                                                          b_sign, this->data[0], this->zero, 0, 0);
        this->data[1] = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(1).template grow_replicate<32>(), T16_8x4), a_sign,
                                                     tmp_b_upper,                                                          b_sign, this->data[1], this->zero, 0, 0);
        this->data[0] = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(2).template grow_replicate<32>(), T16_8x4), a_sign,
                                                     tmp_b_lower,                                                          b_sign, this->data[0], this->zero, 0, 0);
        this->data[1] = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(3).template grow_replicate<32>(), T16_8x4), a_sign,
                                                     tmp_b_lower,                                                          b_sign, this->data[1], this->zero, 0, 0);
        this->zero = false;
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        auto tmp_a = a.template grow_replicate<32>();
             tmp_a = ::shuffle(tmp_a, T16_8x2);
             tmp_a = ::shuffle(tmp_a, T64_2x4);

        const auto tmp_b_upper = b.template extract<8>(0).template grow_replicate<32>();
        const auto tmp_b_lower = b.template extract<8>(1).template grow_replicate<32>();

        this->data[0] = ::mul_elem_32_conf(::shuffle(tmp_a.template extract<8>(0).template grow_replicate<32>(), T16_8x4), a_sign,
                                                     tmp_b_upper,                                                          b_sign, 0);
        this->data[1] = ::mul_elem_32_conf(::shuffle(tmp_a.template extract<8>(1).template grow_replicate<32>(), T16_8x4), a_sign,
                                                     tmp_b_upper,                                                          b_sign, 0);
        this->data[0] = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(2).template grow_replicate<32>(), T16_8x4), a_sign,
                                                     tmp_b_lower,                                                          b_sign, this->data[0], false, 0, 0);
        this->data[1] = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(3).template grow_replicate<32>(), T16_8x4), a_sign,
                                                     tmp_b_lower,                                                          b_sign, this->data[1], false, 0, 0);
        this->zero = false;
    }
};

template <typename TypeA, typename TypeB>
struct mmul_16_16<4, 4, 8, TypeA, TypeB, 32> : public C_block<TypeA, TypeB, 32, 32, 1>
{
    using vector_A_type = vector<TypeA, 16>;
    using vector_B_type = vector<TypeB, 32>;

    using C_block<TypeA, TypeB, 32, 32, 1>::C_block; 

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        auto tmp_a = a.template grow_replicate<32>();
             tmp_a = ::shuffle(tmp_a, T16_4x4);
             tmp_a = ::shuffle(tmp_a, T64_2x4);

        const auto tmp_b_row_0 = b.template extract<8>(0).template grow_replicate<32>();
        const auto tmp_b_row_1 = b.template extract<8>(1).template grow_replicate<32>();
        const auto tmp_b_row_2 = b.template extract<8>(2).template grow_replicate<32>();
        const auto tmp_b_row_3 = b.template extract<8>(3).template grow_replicate<32>();

        this->data = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(0).template grow_replicate<32>(), T16_8x4), a_sign,
                                                  tmp_b_row_0,                                                          b_sign, this->data, this->zero, 0, 0);
        this->data = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(1).template grow_replicate<32>(), T16_8x4), a_sign,
                                                  tmp_b_row_1,                                                          b_sign, this->data, this->zero, 0, 0);
        this->data = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(2).template grow_replicate<32>(), T16_8x4), a_sign,
                                                  tmp_b_row_2,                                                          b_sign, this->data, this->zero, 0, 0);
        this->data = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(3).template grow_replicate<32>(), T16_8x4), a_sign,
                                                  tmp_b_row_3,                                                          b_sign, this->data, this->zero, 0, 0);

        this->zero = false;
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        auto tmp_a = a.template grow_replicate<32>();
             tmp_a = ::shuffle(tmp_a, T16_4x4);
             tmp_a = ::shuffle(tmp_a, T64_2x4);

        const auto tmp_b_row_0 = b.template extract<8>(0).template grow_replicate<32>();
        const auto tmp_b_row_1 = b.template extract<8>(1).template grow_replicate<32>();
        const auto tmp_b_row_2 = b.template extract<8>(2).template grow_replicate<32>();
        const auto tmp_b_row_3 = b.template extract<8>(3).template grow_replicate<32>();

        this->data = ::mul_elem_32_conf(::shuffle(tmp_a.template extract<8>(0).template grow_replicate<32>(), T16_8x4), a_sign,
                                                  tmp_b_row_0,                                                          b_sign, 0);
        this->data = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(1).template grow_replicate<32>(), T16_8x4), a_sign,
                                                  tmp_b_row_1,                                                          b_sign, this->data, false, 0, 0);
        this->data = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(2).template grow_replicate<32>(), T16_8x4), a_sign,
                                                  tmp_b_row_2,                                                          b_sign, this->data, false, 0, 0);
        this->data = ::mac_elem_32_conf(::shuffle(tmp_a.template extract<8>(3).template grow_replicate<32>(), T16_8x4), a_sign,
                                                  tmp_b_row_3,                                                          b_sign, this->data, false, 0, 0);

        this->zero = false;
    }
};

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, int16, int16, 32>   : public mmul_16_16<M, K, N, int16,  int16, 32>  { using mmul_16_16<M, K, N, int16,  int16, 32>::mmul_16_16; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint16, uint16, 32> : public mmul_16_16<M, K, N, uint16, uint16, 32> { using mmul_16_16<M, K, N, uint16, uint16, 32>::mmul_16_16; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, int16, uint16, 32>  : public mmul_16_16<M, K, N, int16,  uint16, 32> { using mmul_16_16<M, K, N, int16,  uint16, 32>::mmul_16_16; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint16, int16, 32>  : public mmul_16_16<M, K, N, uint16, int16, 32>  { using mmul_16_16<M, K, N, uint16, int16, 32>::mmul_16_16; };

}

#endif
 
