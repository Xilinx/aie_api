// SPDX-License-Identifier: MIT
// Copyright (C) 2025-2026 Advanced Micro Devices, Inc.

#include "mmul_8_8.hpp"

namespace aie::detail {

template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_8_4;

template <typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_8_4<8, 8, 8, TypeA, TypeB, AccumBits> : public mmul_8_8<8, 8, 8, TypeA, utils::get_next_integer_type_t<TypeB>, AccumBits>
{
    using impl_TypeB = utils::get_next_integer_type_t<TypeB>;

    using impl_type = mmul_8_8<8, 8, 8, TypeA, impl_TypeB, AccumBits>;

    using vector_A_type = vector<TypeA, 64>;
    using vector_B_type = vector<TypeB, 64>;

    __aie_inline
    mmul_8_4() :
        impl_type()
    {
    }

    template <typename T>
    __aie_inline
    explicit mmul_8_4(const vector<T, 64> &v, int shift = 0) :
        impl_type(v, shift)
    {
    }

    template <typename Acc>
    __aie_inline
    explicit mmul_8_4(const accum<Acc, 64> &a, bool to_zero = false) :
        impl_type(a, to_zero)
    {
    }

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        // Unpack the second operand to 8b
        impl_type::mac(a, a_sign, b.template unpack_sign<impl_TypeB>(b_sign), b_sign);
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        // Unpack the second operand to 8b
        impl_type::mul(a, a_sign, b.template unpack_sign<impl_TypeB>(b_sign), b_sign);
    }
};

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, int8, int4, 32>   : public mmul_8_4<M, K, N, int8,  int4, 32>  { using mmul_8_4<M, K, N, int8,  int4, 32>::mmul_8_4; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint8, uint4, 32> : public mmul_8_4<M, K, N, uint8, uint4, 32> { using mmul_8_4<M, K, N, uint8, uint4, 32>::mmul_8_4; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, int8, uint4, 32>  : public mmul_8_4<M, K, N, int8,  uint4, 32> { using mmul_8_4<M, K, N, int8,  uint4, 32>::mmul_8_4; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint8, int4, 32>  : public mmul_8_4<M, K, N, uint8, int4, 32>  { using mmul_8_4<M, K, N, uint8, int4, 32>::mmul_8_4; };

}
