// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMUL_16_8__HPP__
#define __AIE_API_DETAIL_AIE4_MMUL_16_8__HPP__

#include "../vector.hpp"
#include "../../utils.hpp"

namespace aie::detail {


template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_16_8;

template <typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_16_8<8, 8, 8, TypeA, TypeB, AccumBits>
{
    using vector_A_type = vector<TypeA, 64>;
    using vector_B_type = vector<TypeB, 64>;

    using accum_type = accum<std::conditional_t<AccumBits <= 32, acc32, acc64>, 64>;
    using accum_internal_type = accum<acc32, 64>;

    accum_internal_type acc_lo;
    accum_internal_type acc_hi;

    bool zero_lo;
    bool zero_hi;

    static constexpr void staging_to_matrix()
    {
        if      constexpr (std::is_same_v<TypeB, int8>)  ::staging_to_matrix_m64x64int8();
        else if constexpr (std::is_same_v<TypeB, uint8>) ::staging_to_matrix_m64x64uint8();
    };

    __aie_inline
    mmul_16_8() :
        zero_lo(true),
        zero_hi(true)
    {}

    template <typename T>
    __aie_inline
    explicit mmul_16_8(const vector<T, 64> &v, int shift = 0) :
        acc_lo(v, shift),
        zero_lo(false),
        zero_hi(true)
    {
    }

    __aie_inline
    explicit mmul_16_8(const accum_type &a, bool to_zero = false) :
        zero_lo(to_zero),
        zero_hi(to_zero)
    {
        if (chess_manifest(to_zero))
            return;

        for (unsigned i = 0; i < 4; ++i) {
            vector<int32, 32> vec = (v32int32)a.template extract<16>(i);

            auto [lo, hi] = interleave_unzip<int32, 16>::run(vec.extract<16>(0), vec.extract<16>(1), 1);

            acc_lo.template insert<16>(i, (v16acc32)lo);
            acc_hi.template insert<16>(i, (v16acc32)hi);
        }
    }

    __aie_inline
    explicit mmul_16_8(const accum<acc32, 64> &a, bool to_zero = false) requires(AccumBits <= 32) :
        acc_lo(a),
        zero_lo(to_zero),
        zero_hi(true)
    {
    }

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        vector<TypeA, 32> a_lo = a.template extract<32>(0);
        vector<TypeA, 32> a_hi = a.template extract<32>(1);

        ::set_staging_8x8_8x8(b);
        staging_to_matrix();

        acc_lo = ::mac_8x8_8x8_conf((v64int8)::shuffle(a_lo, a_hi, T8_64x2_lo), acc_lo,  false, b_sign, zero_lo);
        acc_hi = ::mac_8x8_8x8_conf((v64int8)::shuffle(a_lo, a_hi, T8_64x2_hi), acc_hi, a_sign, b_sign, zero_hi);

        zero_lo = false;
        zero_hi = false;
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        vector<TypeA, 32> a_lo = a.template extract<32>(0);
        vector<TypeA, 32> a_hi = a.template extract<32>(1);

        ::set_staging_8x8_8x8(b);
        staging_to_matrix();

        acc_lo = ::mac_8x8_8x8_conf((v64int8)::shuffle(a_lo, a_hi, T8_64x2_lo), ::undef_v64acc32(),  false, b_sign, true);
        acc_hi = ::mac_8x8_8x8_conf((v64int8)::shuffle(a_lo, a_hi, T8_64x2_hi), ::undef_v64acc32(), a_sign, b_sign, true);

        zero_lo = false;
        zero_hi = false;
    }

    template <typename T>
    __aie_inline
    vector<T, 64> to_vector_sign(bool v_sign, int shift = 0) const
    {
        return to_accum().template to_vector_sign<T>(v_sign, shift);
    }

    template <typename T>
    __aie_inline
    vector<T, 64> to_vector(int shift = 0) const
    {
        return to_accum().template to_vector<T>(shift);
    }

    // Combine partial results from hi and lo accumulators
    __aie_inline
    auto to_accum() const
    {
        accum<acc64, 64> ret;

        for (unsigned i = 0; i < 4; ++i) {
            v16int32 lo = (v16int32) acc_lo.template extract<16>(i);

            accum<acc64, 16> lo_acc = ::mul_elem_16(lo, 1);
            accum<acc64, 16> out;

            if (zero_hi) {
                out = lo_acc;
            }
            else {
                v16int32 hi = (v16int32) acc_hi.template extract<16>(i);
                out = ::mac_elem_16_conf(hi, 256, lo_acc, zero_hi, false, false);
            }

            ret.insert(i, out);
        }

        if constexpr (AccumBits <= 32) {
            // Narrow result to 32b accumulator
            accum<acc32, 64> ret32(ret.template to_vector<int32>());

            return ret32;
        }
        else {
            // Return 64b accumulator
            return ret;
        }
    }
};

template <typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_16_8<4, 8, 8, TypeA, TypeB, AccumBits> : public mmul_16_8<8, 8, 8, TypeA, TypeB, AccumBits>
{
    using impl_type = mmul_16_8<8, 8, 8, TypeA, TypeB, AccumBits>;
    using vector_A_type = vector<TypeA, 32>;
    using vector_B_type = vector<TypeB, 64>;

    __aie_inline
    mmul_16_8() :
        impl_type()
    {}

    template <typename T>
    __aie_inline
    explicit mmul_16_8(const vector<T, 32> &v, int shift = 0) :
        impl_type(v.template grow<64>(), shift)
    {
    }

    template <typename Acc>
    __aie_inline
    explicit mmul_16_8(const accum<Acc, 32> &a, bool to_zero = false) :
        impl_type(a.template grow<64>(), to_zero)
    {
    }

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        // Grow the size of the input A vector. Contents do not matter as half of the results will be ignored
        impl_type::mac(a.template grow<64>(), a_sign, b, b_sign);
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        // Grow the size of the input A vector. Contents do not matter as half of the results will be ignored
        impl_type::mul(a.template grow<64>(), a_sign, b, b_sign);
    }

    template <typename T>
    __aie_inline
    vector<T, 32> to_vector_sign(bool v_sign, int shift = 0) const
    {
        // Ignore half of the results
        return impl_type::template to_vector_sign<T>(v_sign, shift).template extract<32>(0);
    }

    template <typename T>
    __aie_inline
    vector<T, 32> to_vector(int shift = 0) const
    {
        // Ignore half of the results
        return impl_type::template to_vector<T>(shift).template extract<32>(0);
    }

    __aie_inline
    auto to_accum() const
    {
        // Ignore half of the results
        return impl_type::to_accum().template extract<32>(0);
    }
};

template <typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_16_8<8, 4, 8, TypeA, TypeB, AccumBits> : public mmul_16_8<8, 8, 8, TypeA, TypeB, AccumBits>
{
    using impl_type = mmul_16_8<8, 8, 8, TypeA, TypeB, AccumBits>;
    using vector_A_type = vector<TypeA, 32>;
    using vector_B_type = vector<TypeB, 32>;

    __aie_inline
    mmul_16_8() :
        impl_type()
    {
    }

    template <typename T>
    __aie_inline
    explicit mmul_16_8(const vector<T, 64> &v, int shift = 0) :
        impl_type(v, shift)
    {
    }

    template <typename Acc>
    __aie_inline
    explicit mmul_16_8(const accum<Acc, 64> &a, bool to_zero = false) :
        impl_type(a, to_zero)
    {
    }

    __aie_inline
    static vector<TypeA, 64> pad_A(const vector_A_type &a)
    {
        vector<TypeA, 64> full_a = interleave_zip<TypeA, 64>::run(a.template grow<64>(), zeros<TypeA, 64>::run(), 4).first;

        return full_a;
    }

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        // Pad the right size of the matrix with zeros so 8x8x8 can be used
        impl_type::mac(pad_A(a), a_sign, b.template grow<64>(), b_sign);
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        // Pad the right size of the matrix with zeros so 8x8x8 can be used
        impl_type::mul(pad_A(a), a_sign, b.template grow<64>(), b_sign);
    }
};

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N,  int16,  int8, 32> : public mmul_16_8<M, K, N,  int16,  int8, 32> { using mmul_16_8<M, K, N,  int16,  int8, 32>::mmul_16_8; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint16, uint8, 32> : public mmul_16_8<M, K, N, uint16, uint8, 32> { using mmul_16_8<M, K, N, uint16, uint8, 32>::mmul_16_8; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, int16, uint8, 32>  : public mmul_16_8<M, K, N, int16,  uint8, 32> { using mmul_16_8<M, K, N, int16,  uint8, 32>::mmul_16_8; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, uint16, int8, 32>  : public mmul_16_8<M, K, N, uint16,  int8, 32> { using mmul_16_8<M, K, N, uint16,  int8, 32>::mmul_16_8; };

}

#endif

