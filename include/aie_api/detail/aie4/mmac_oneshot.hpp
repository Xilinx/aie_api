// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMAC_ONESHOT__HPP__
#define __AIE_API_DETAIL_AIE4_MMAC_ONESHOT__HPP__

#include "../vector.hpp"
#include "../../utils.hpp"

namespace aie::detail {

namespace {
template <typename  T, unsigned N> struct vec_type       { using type = vector<T, N>; };
template <BlockType T, unsigned N> struct vec_type<T, N> { using type = block_vector<T, N>; };

template <typename T, unsigned N>
using vec_type_t = typename vec_type<T, N>::type;
}

template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits, accum_ownership Ownership = accum_ownership::owned>
struct mmac_oneshot : public C_block<TypeA, TypeB, 32, M*N, 1, Ownership>
{
    static constexpr bool is_block_type = is_valid_block_type_v<TypeA> || is_valid_block_type_v<TypeB>;

    static constexpr unsigned staging_elems = 2u * K;

    using C_block<TypeA, TypeB, 32, M*N, 1, Ownership>::C_block;

    template <mmac_mode Mode, typename T = TypeB>
    static constexpr void staging_to_matrix()
    {
        if constexpr (Mode == mmac_mode::bcast_8x8 || Mode == mmac_mode::bcast_convo) {
            if      constexpr (std::is_same_v<T,   int8>) ::staging_to_matrix_m64x64int8();
            else if constexpr (std::is_same_v<T,  uint8>) ::staging_to_matrix_m64x64uint8();
            else if constexpr (std::is_same_v<T, float8>) ::staging_to_matrix_m64x64float8();
        }
        else {
            if      constexpr(std::is_same_v<T,   int4>)       ::staging_to_matrix_m128x64int4();
            else if constexpr(std::is_same_v<T,  uint4>)       ::staging_to_matrix_m128x64uint4();
            else if constexpr(std::is_same_v<T,   int8>)       ::staging_to_matrix_m64x64int8();
            else if constexpr(std::is_same_v<T,  uint8>)       ::staging_to_matrix_m64x64uint8();
#if __AIE_API_SMALLINT_SUPPORT__
            else if constexpr(std::is_same_v<T,   int1>)       ::staging_to_matrix_m64x64int8();
            else if constexpr(std::is_same_v<T,  uint1>)       ::staging_to_matrix_m64x64uint8();
            else if constexpr(std::is_same_v<T,   int2>)       ::staging_to_matrix_m64x64int8();
            else if constexpr(std::is_same_v<T,  uint2>)       ::staging_to_matrix_m64x64uint8();
#endif
#if __AIE_API_SMALLFP_SUPPORT__
            else if constexpr(std::is_same_v<T, float4>)       ::staging_to_matrix_m64x64float8();
            else if constexpr(std::is_same_v<T, float6>)       ::staging_to_matrix_m64x64float8();
#endif
            else if constexpr(std::is_same_v<T, float8>)       ::staging_to_matrix_m64x64float8();
#if __AIE_ARCH__ == 40
            else if constexpr(std::is_same_v<T, mx6>)          ::staging_to_matrix_m128x64mx6();
            else if constexpr(std::is_same_v<T, mx6b>)         ::staging_to_matrix_m128x64mx6b();
#elif __AIE_ARCH__ == 42
            else if constexpr(std::is_same_v<T, bfloat16>)     ::staging_to_matrix_m32x64bfloat16();
            else if constexpr(std::is_same_v<T, mxint8_ebs8>)  ::staging_to_matrix_m64x64mxint8_ebs8();
            else if constexpr(std::is_same_v<T, mxint8_ebs16>) ::staging_to_matrix_m64x64mxint8_ebs16();
            else if constexpr(std::is_same_v<T, mxint8_ebs32>) ::staging_to_matrix_m64x64mxint8_ebs32();
            else if constexpr(std::is_same_v<T, mxfp4>)        ::staging_to_matrix_m64x64mxfp8();
            else if constexpr(std::is_same_v<T, mxfp6>)        ::staging_to_matrix_m64x64mxfp8();
            else if constexpr(std::is_same_v<T, mxfp8>)        ::staging_to_matrix_m64x64mxfp8();
#endif
        }
    };

    template <mmac_mode Mode>
    __aie_inline void commit_b(void)
    {
        staging_to_matrix<Mode>();
    }

    template <mmac_mode Mode = mmac_mode::default_mode, TensorBufferStream Source>
        requires (Mode == mmac_mode::default_mode)
    __aie_inline void set_b(Source& b, bool sign = is_signed_v<typename Source::elem_type>)
    {
        using T = typename Source::elem_type;
        static_assert(std::is_same_v<TypeB, T>, "TBS source incompatible with mmul");

        uint5_t idx = 0;
        for (unsigned i = 0; i < 32; ++i) {
            if constexpr (is_block_type)
                b.pop_to_staging(idx);
#if __AIE_API_SMALLFP_SUPPORT__
            else if constexpr (std::is_same_v<T, float6>)
                b.pop_to_staging(idx);
#endif
#if __AIE_API_SMALLINT_SUPPORT__
            else if constexpr (type_bits_v<T> <= 2)
                if constexpr (is_stream_based_tbs_v<Source>)
                    b.pop_to_staging(idx);
                else
                    ::insert_staging(b.pop().unpack_sign(), idx++);
#endif
            else
                ::insert_staging(b.pop(), idx++);
        }
        commit_b<Mode>();
    }

    __aie_inline void load_b(const vec_type_t<TypeB, staging_elems>& b, uint5_t idx = 0)
        requires (!is_block_type)
    {
        ::insert_staging(b, idx);
    }

    template <mmac_mode Mode, typename T = TypeB>
        requires (Mode == mmac_mode::bcast_8x8)
    __aie_inline void set_b(const vector<T, 64>& b)
    {
        static_assert(utils::is_one_of_v<T, int8, uint8, float8>, "Only int8, uint8, and float8 are supported for bcast_8x8");

#if AIE_API_NATIVE && __AIE_API_NATIVE_MANTISSA_STAGING__   
        if constexpr (is_block_type) {
            [](auto mantissas) __aie_inline {
                if      constexpr (std::is_same_v<TypeB, mxint8_ebs8>)  ::set_staging_mxint8_ebs8_mantissas_8x8_8x8(mantissas);
                else if constexpr (std::is_same_v<TypeB, mxint8_ebs16>) ::set_staging_mxint8_ebs16_mantissas_8x8_8x8(mantissas);
                else if constexpr (std::is_same_v<TypeB, mxint8_ebs32>) ::set_staging_mxint8_ebs32_mantissas_8x8_8x8(mantissas);
                else                                                    ::set_staging_mxfp8_mantissas_8x8_8x8(mantissas);
            }(b);
            staging_to_matrix<mmac_mode::default_mode, TypeB>();
        }
        else
#endif
        {
            ::set_staging_8x8_8x8(b);
            staging_to_matrix<Mode, T>();
        }
    }

    template <mmac_mode Mode, typename T = TypeB>
        requires (Mode == mmac_mode::bcast_convo)
    __aie_inline void set_b(const vector<T, 128>& b)
    {
        static_assert(utils::is_one_of_v<T, int8, uint8, float8>, "Only int8, uint8, and float8 are supported for bcast_convo");
        ::set_staging_convo(b);
        staging_to_matrix<Mode, T>();
    }

    template <mmac_mode Mode, typename T = TypeB>
        requires (Mode == mmac_mode::bcast_convo)
    __aie_inline void set_b(const vector<T, 128>& b1, const vector<T, 64>& b2)
    {
        static_assert(utils::is_one_of_v<T, int8, uint8, float8>, "Only int8, uint8, and float8 are supported for bcast_convo");
        ::set_staging_convo(b1, b2);
        staging_to_matrix<Mode, T>();
    }

    template <mmac_mode Mode = mmac_mode::default_mode, typename VecA>
    __aie_inline auto mulmac_fn(const VecA &a, bool a_sign, bool b_sign, auto acc, bool zero_acc)
    {
        if constexpr (Mode == mmac_mode::default_mode) {
            if constexpr (is_floating_point_v<TypeA> && is_floating_point_v<TypeB>) return ::mac_conf(a, acc, zero_acc);
            else                                                                    return ::mac_conf(a, a_sign, b_sign, acc, zero_acc);
        }
        else if constexpr (Mode == mmac_mode::bcast_8x8) {
            if constexpr (is_floating_point_v<TypeA> && is_floating_point_v<TypeB>) return ::mac_8x8_8x8_conf(a, acc, zero_acc);
            else                                                                    return ::mac_8x8_8x8_conf(a, acc, a_sign, b_sign, zero_acc);
        }
        else if constexpr (Mode == mmac_mode::bcast_convo) {
            if constexpr (is_floating_point_v<TypeA> && is_floating_point_v<TypeB>) return ::mac_convo(a, acc, zero_acc);
            else                                                                    return ::mac_convo(a, acc, a_sign, b_sign, zero_acc);
        }
    }

    template <mmac_mode Mode = mmac_mode::default_mode, typename VecA>
    __aie_inline void mac(const VecA &a, bool a_sign, bool b_sign)
    {
        this->data = mulmac_fn<Mode>(a, a_sign, b_sign, this->data, this->zero);
        this->zero = false;
    }

    template <mmac_mode Mode = mmac_mode::default_mode, typename VecA>
    __aie_inline void mul(const VecA &a, bool a_sign, bool b_sign)
    {
        this->data = mulmac_fn<Mode>(a, a_sign, b_sign, this->data, true);
        this->zero = false;
    }
};

// Default implementations (backward compatible, Ownership = accum_ownership::owned)
#if __AIE_API_SMALLINT_SUPPORT__
template <> struct mmul<1,  64, 64,  int8,  int1, 32> : public mmac_oneshot<1,  64, 64,  int8,  int1, 32> { using mmac_oneshot<1,  64, 64,  int8,  int1, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64,  int8, uint1, 32> : public mmac_oneshot<1,  64, 64,  int8, uint1, 32> { using mmac_oneshot<1,  64, 64,  int8, uint1, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8,  int1, 32> : public mmac_oneshot<1,  64, 64, uint8,  int1, 32> { using mmac_oneshot<1,  64, 64, uint8,  int1, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8, uint1, 32> : public mmac_oneshot<1,  64, 64, uint8, uint1, 32> { using mmac_oneshot<1,  64, 64, uint8, uint1, 32>::mmac_oneshot; };

template <> struct mmul<1,  64, 64,  int8,  int2, 32> : public mmac_oneshot<1,  64, 64,  int8,  int2, 32> { using mmac_oneshot<1,  64, 64,  int8,  int2, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64,  int8, uint2, 32> : public mmac_oneshot<1,  64, 64,  int8, uint2, 32> { using mmac_oneshot<1,  64, 64,  int8, uint2, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8,  int2, 32> : public mmac_oneshot<1,  64, 64, uint8,  int2, 32> { using mmac_oneshot<1,  64, 64, uint8,  int2, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8, uint2, 32> : public mmac_oneshot<1,  64, 64, uint8, uint2, 32> { using mmac_oneshot<1,  64, 64, uint8, uint2, 32>::mmac_oneshot; };
#endif

template <> struct mmul<1, 128, 64,  int4,  int4, 32> : public mmac_oneshot<1, 128, 64,  int4,  int4, 32> { using mmac_oneshot<1, 128, 64,  int4,  int4, 32>::mmac_oneshot; };
template <> struct mmul<1, 128, 64,  int4, uint4, 32> : public mmac_oneshot<1, 128, 64,  int4, uint4, 32> { using mmac_oneshot<1, 128, 64,  int4, uint4, 32>::mmac_oneshot; };
template <> struct mmul<1, 128, 64, uint4,  int4, 32> : public mmac_oneshot<1, 128, 64, uint4,  int4, 32> { using mmac_oneshot<1, 128, 64, uint4,  int4, 32>::mmac_oneshot; };
template <> struct mmul<1, 128, 64, uint4, uint4, 32> : public mmac_oneshot<1, 128, 64, uint4, uint4, 32> { using mmac_oneshot<1, 128, 64, uint4, uint4, 32>::mmac_oneshot; };

template <> struct mmul<1,  64, 64,  int8,  int8, 32> : public mmac_oneshot<1,  64, 64,  int8,  int8, 32> { using mmac_oneshot<1,  64, 64,  int8,  int8, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64,  int8, uint8, 32> : public mmac_oneshot<1,  64, 64,  int8, uint8, 32> { using mmac_oneshot<1,  64, 64,  int8, uint8, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8,  int8, 32> : public mmac_oneshot<1,  64, 64, uint8,  int8, 32> { using mmac_oneshot<1,  64, 64, uint8,  int8, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8, uint8, 32> : public mmac_oneshot<1,  64, 64, uint8, uint8, 32> { using mmac_oneshot<1,  64, 64, uint8, uint8, 32>::mmac_oneshot; };

#if __AIE_API_SMALLFP_SUPPORT__
template <> struct mmul<1,  64, 64, float8, float4, 32> : public mmac_oneshot<1, 64, 64, float8, float4, 32> { using mmac_oneshot<1, 64, 64, float8, float4, 32>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, float8, float6, 32> : public mmac_oneshot<1, 64, 64, float8, float6, 32> { using mmac_oneshot<1, 64, 64, float8, float6, 32>::mmac_oneshot; };
#endif
template <> struct mmul<1,  64, 64, float8, float8, 32> : public mmac_oneshot<1, 64, 64, float8, float8, 32> { using mmac_oneshot<1, 64, 64, float8, float8, 32>::mmac_oneshot; };

#if __AIE_ARCH__ == 40
template <> struct mmul<1, 128, 64, mx6,  mx6,  32> : public mmac_oneshot<1, 128, 64, mx6,  mx6,  32> { using mmac_oneshot<1, 128, 64, mx6,  mx6,  32>::mmac_oneshot; };
template <> struct mmul<1, 128, 64, mx6b, mx6b, 32> : public mmac_oneshot<1, 128, 64, mx6b, mx6b, 32> { using mmac_oneshot<1, 128, 64, mx6b, mx6b, 32>::mmac_oneshot; };
#elif __AIE_ARCH__ == 42
template <> struct mmul<1, 32, 64, bfloat16, bfloat16, 32> : public mmac_oneshot<1, 32, 64, bfloat16, bfloat16, 32> { using mmac_oneshot<1, 32, 64, bfloat16, bfloat16, 32>::mmac_oneshot; };

template <> struct mmul<1, 64, 64, mxint8_ebs8,  mxint8_ebs8,  32> : public mmac_oneshot<1, 64, 64, mxint8_ebs8,  mxint8_ebs8,  32> { using mmac_oneshot<1, 64, 64, mxint8_ebs8,  mxint8_ebs8,  32>::mmac_oneshot; };
template <> struct mmul<1, 64, 64, mxint8_ebs16, mxint8_ebs16, 32> : public mmac_oneshot<1, 64, 64, mxint8_ebs16, mxint8_ebs16, 32> { using mmac_oneshot<1, 64, 64, mxint8_ebs16, mxint8_ebs16, 32>::mmac_oneshot; };
template <> struct mmul<1, 64, 64, mxint8_ebs32, mxint8_ebs32, 32> : public mmac_oneshot<1, 64, 64, mxint8_ebs32, mxint8_ebs32, 32> { using mmac_oneshot<1, 64, 64, mxint8_ebs32, mxint8_ebs32, 32>::mmac_oneshot; };

template <> struct mmul<1, 64, 64, mxfp4, mxfp4, 32> : public mmac_oneshot<1, 64, 64, mxfp4, mxfp4, 32> { using mmac_oneshot<1, 64, 64, mxfp4, mxfp4, 32>::mmac_oneshot; };
template <> struct mmul<1, 64, 64, mxfp6, mxfp6, 32> : public mmac_oneshot<1, 64, 64, mxfp6, mxfp6, 32> { using mmac_oneshot<1, 64, 64, mxfp6, mxfp6, 32>::mmac_oneshot; };
template <> struct mmul<1, 64, 64, mxfp8, mxfp8, 32> : public mmac_oneshot<1, 64, 64, mxfp8, mxfp8, 32> { using mmac_oneshot<1, 64, 64, mxfp8, mxfp8, 32>::mmac_oneshot; };
#endif


// Reference-based implementations (Ownership = accum_ownership::ref) - for user-managed accumulators
#if __AIE_API_SMALLINT_SUPPORT__
template <> struct mmul<1,  64, 64,  int8,  int1, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64,  int8,  int1, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64,  int8,  int1, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64,  int8, uint1, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64,  int8, uint1, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64,  int8, uint1, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8,  int1, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64, uint8,  int1, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64, uint8,  int1, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8, uint1, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64, uint8, uint1, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64, uint8, uint1, 32, accum_ownership::ref>::mmac_oneshot; };
                                                                                                                                                                                                                             
template <> struct mmul<1,  64, 64,  int8,  int2, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64,  int8,  int2, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64,  int8,  int2, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64,  int8, uint2, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64,  int8, uint2, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64,  int8, uint2, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8,  int2, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64, uint8,  int2, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64, uint8,  int2, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8, uint2, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64, uint8, uint2, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64, uint8, uint2, 32, accum_ownership::ref>::mmac_oneshot; };
#endif

template <> struct mmul<1, 128, 64,  int4,  int4, 32, accum_ownership::ref> : public mmac_oneshot<1, 128, 64,  int4,  int4, 32, accum_ownership::ref> { using mmac_oneshot<1, 128, 64,  int4,  int4, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1, 128, 64,  int4, uint4, 32, accum_ownership::ref> : public mmac_oneshot<1, 128, 64,  int4, uint4, 32, accum_ownership::ref> { using mmac_oneshot<1, 128, 64,  int4, uint4, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1, 128, 64, uint4,  int4, 32, accum_ownership::ref> : public mmac_oneshot<1, 128, 64, uint4,  int4, 32, accum_ownership::ref> { using mmac_oneshot<1, 128, 64, uint4,  int4, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1, 128, 64, uint4, uint4, 32, accum_ownership::ref> : public mmac_oneshot<1, 128, 64, uint4, uint4, 32, accum_ownership::ref> { using mmac_oneshot<1, 128, 64, uint4, uint4, 32, accum_ownership::ref>::mmac_oneshot; };

template <> struct mmul<1,  64, 64,  int8,  int8, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64,  int8,  int8, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64,  int8,  int8, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64,  int8, uint8, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64,  int8, uint8, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64,  int8, uint8, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8,  int8, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64, uint8,  int8, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64, uint8,  int8, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, uint8, uint8, 32, accum_ownership::ref> : public mmac_oneshot<1,  64, 64, uint8, uint8, 32, accum_ownership::ref> { using mmac_oneshot<1,  64, 64, uint8, uint8, 32, accum_ownership::ref>::mmac_oneshot; };

#if __AIE_API_SMALLFP_SUPPORT__
template <> struct mmul<1,  64, 64, float8, float4, 32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, float8, float4, 32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, float8, float4, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1,  64, 64, float8, float6, 32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, float8, float6, 32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, float8, float6, 32, accum_ownership::ref>::mmac_oneshot; };
#endif
template <> struct mmul<1,  64, 64, float8, float8, 32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, float8, float8, 32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, float8, float8, 32, accum_ownership::ref>::mmac_oneshot; };

#if __AIE_ARCH__ == 40
template <> struct mmul<1, 128, 64, mx6,  mx6,  32, accum_ownership::ref> : public mmac_oneshot<1, 128, 64, mx6,  mx6,  32, accum_ownership::ref> { using mmac_oneshot<1, 128, 64, mx6,  mx6,  32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1, 128, 64, mx6b, mx6b, 32, accum_ownership::ref> : public mmac_oneshot<1, 128, 64, mx6b, mx6b, 32, accum_ownership::ref> { using mmac_oneshot<1, 128, 64, mx6b, mx6b, 32, accum_ownership::ref>::mmac_oneshot; };
#elif __AIE_ARCH__ == 42
template <> struct mmul<1, 32, 64, bfloat16, bfloat16, 32, accum_ownership::ref> : public mmac_oneshot<1, 32, 64, bfloat16, bfloat16, 32, accum_ownership::ref> { using mmac_oneshot<1, 32, 64, bfloat16, bfloat16, 32, accum_ownership::ref>::mmac_oneshot; };

template <> struct mmul<1, 64, 64, mxint8_ebs8,  mxint8_ebs8,  32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, mxint8_ebs8,  mxint8_ebs8,  32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, mxint8_ebs8,  mxint8_ebs8,  32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1, 64, 64, mxint8_ebs16, mxint8_ebs16, 32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, mxint8_ebs16, mxint8_ebs16, 32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, mxint8_ebs16, mxint8_ebs16, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1, 64, 64, mxint8_ebs32, mxint8_ebs32, 32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, mxint8_ebs32, mxint8_ebs32, 32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, mxint8_ebs32, mxint8_ebs32, 32, accum_ownership::ref>::mmac_oneshot; };

template <> struct mmul<1, 64, 64, mxfp4, mxfp4, 32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, mxfp4, mxfp4, 32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, mxfp4, mxfp4, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1, 64, 64, mxfp6, mxfp6, 32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, mxfp6, mxfp6, 32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, mxfp6, mxfp6, 32, accum_ownership::ref>::mmac_oneshot; };
template <> struct mmul<1, 64, 64, mxfp8, mxfp8, 32, accum_ownership::ref> : public mmac_oneshot<1, 64, 64, mxfp8, mxfp8, 32, accum_ownership::ref> { using mmac_oneshot<1, 64, 64, mxfp8, mxfp8, 32, accum_ownership::ref>::mmac_oneshot; };
#endif

} // namespace aie::detail
#endif

