// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMUL__HPP__
#define __AIE_API_DETAIL_AIE4_MMUL__HPP__

#if __AIECC__
#define __aie_relaxed_element_extract
#elif __chess__
#define __aie_relaxed_element_extract [[chess::relaxed_element_extract]]
#else
#define __aie_relaxed_element_extract
#endif

namespace aie::detail {

template <typename TypeA> struct accum_block;
template <>               struct accum_block<int4>     { using type = m32x64acc32;    };
template <>               struct accum_block<uint4>    { using type = m32x64acc32;    };
template <>               struct accum_block<int8>     { using type = m32x64acc32;    };
template <>               struct accum_block<uint8>    { using type = m32x64acc32;    };
template <>               struct accum_block<int16>    { using type = m32x64acc32;    };
template <>               struct accum_block<float4>   { using type = m32x64accfloat; };
template <>               struct accum_block<float6>   { using type = m32x64accfloat; };
template <>               struct accum_block<float8>   { using type = m32x64accfloat; };
#if __AIE_ARCH__ == 42
template <>               struct accum_block<bfloat16> { using type = m32x64accfloat; };
#endif
#if __AIE_API_MX6_SUPPORT__
template <>               struct accum_block<mx6>      { using type = m32x64accfloat; };
template <>               struct accum_block<mx6b>     { using type = m32x64accfloat; };
#endif
#if __AIE_API_MXINT_SUPPORT__
template <>               struct accum_block<mxint8_ebs8>  { using type = m32x64accfloat; };
template <>               struct accum_block<mxint8_ebs16> { using type = m32x64accfloat; };
template <>               struct accum_block<mxint8_ebs32> { using type = m32x64accfloat; };
#endif
#if __AIE_API_MXFP_SUPPORT__
template <>               struct accum_block<mxfp4> { using type = m32x64accfloat; };
template <>               struct accum_block<mxfp6> { using type = m32x64accfloat; };
template <>               struct accum_block<mxfp8> { using type = m32x64accfloat; };
#endif

template <typename TypeA>
using accum_block_t = typename accum_block<TypeA>::type;

template <typename AccBlockT, unsigned NumAccums> struct internal_storage { using type = std::array<AccBlockT, NumAccums / 32>; };

template <typename TypeA, unsigned NumAccums>
using internal_storage_t = typename internal_storage<accum_block_t<TypeA>, NumAccums>::type;

template <typename Type1, unsigned Type1Bits, typename Type2, unsigned Type2Bits> struct valid_mmac : std::false_type {};
template <typename Type1, typename Type2> struct valid_mmac<Type1,     4, Type2,     4> : std::true_type {};
#if __AIE_API_SMALLINT_SUPPORT__
template <typename Type1, typename Type2> struct valid_mmac<Type1,     8, Type2,     1> : std::true_type {};
template <typename Type1, typename Type2> struct valid_mmac<Type1,     8, Type2,     2> : std::true_type {};
#endif
template <typename Type1, typename Type2> struct valid_mmac<Type1,     8, Type2,     8> : std::true_type {};
template <typename Type1, typename Type2> struct valid_mmac<Type1,    16, Type2,     8> : std::true_type {};
template <typename Type1, typename Type2> struct valid_mmac<Type1,     8, Type2,    16> : std::true_type {};
#if __AIE_ARCH__ == 42
template <>                               struct valid_mmac<bfloat16, 16, bfloat16, 16> : std::true_type {};
#endif
#if __AIE_API_SMALLFP_SUPPORT__
template <>                               struct valid_mmac<float8, 8, float4, 4> : std::true_type {};
template <>                               struct valid_mmac<float4, 4, float4, 4> : std::true_type {};
template <>                               struct valid_mmac<float8, 8, float6, 6> : std::true_type {};
template <>                               struct valid_mmac<float6, 6, float6, 6> : std::true_type {};
#endif
#if __AIE_API_MX6_SUPPORT__
template <>                               struct valid_mmac<mx6,  5, mx6,  5> : std::true_type {};
template <>                               struct valid_mmac<mx6b, 5, mx6b, 5> : std::true_type {};
#endif
#if __AIE_API_MXINT_SUPPORT__
template <>                               struct valid_mmac<mxint8_ebs8,  8, mxint8_ebs8,  8> : std::true_type {};
template <>                               struct valid_mmac<mxint8_ebs16, 8, mxint8_ebs16, 8> : std::true_type {};
template <>                               struct valid_mmac<mxint8_ebs32, 8, mxint8_ebs32, 8> : std::true_type {};
#endif
#if __AIE_API_MXFP_SUPPORT__
template <>                               struct valid_mmac<mxfp4, 4, mxfp4, 4> : std::true_type {};
template <>                               struct valid_mmac<mxfp6, 6, mxfp6, 6> : std::true_type {};
template <>                               struct valid_mmac<mxfp8, 8, mxfp8, 8> : std::true_type {};
#endif

template <typename TypeA, typename TypeB, unsigned AccumBits, unsigned Elems, unsigned NumAccums>
    requires (valid_mmac<TypeA, type_bits_v<TypeA>, TypeB, type_bits_v<TypeB>>::value &&
              (NumAccums == 32 || NumAccums == 64))
struct C_block_mmac<TypeA, TypeB, AccumBits, Elems, NumAccums>
{
    using           accum_tag = accum_tag_for_mul_types<TypeA, TypeB, AccumBits>;
    using          accum_type = accum<accum_tag, Elems>;
    using internal_accum_type = internal_storage_t<TypeA, NumAccums>;
    using indexed_accum_block_type = accum_block_t<TypeA>;

    static constexpr unsigned num_blocks = NumAccums / 32;

    __aie_inline void set_accum_block_attributes () {
        if constexpr (num_blocks == 2) {
            indexed_accum_block_type chess_storage( EM0 ) temp0 __aie_relaxed_element_extract = data[0];  data[0] = chess_copy(temp0);
            indexed_accum_block_type chess_storage( EM1 ) temp1 __aie_relaxed_element_extract = data[1];  data[1] = chess_copy(temp1);
        } else {
            indexed_accum_block_type temp0 __aie_relaxed_element_extract = data[0];  data[0] = chess_copy(temp0);
        }
    }

    internal_accum_type data;
    uint5_t    b_idx;
    bool       zero;

    __aie_inline
    C_block_mmac() : b_idx(0), zero(true)
    {
        set_accum_block_attributes();
    }

    __aie_inline
    C_block_mmac(bool to_zero) : b_idx(0), zero(to_zero)
    {
        set_accum_block_attributes();
    }

    __aie_inline
    C_block_mmac(const accum_type &acc, bool to_zero = false) : b_idx(0), zero(to_zero)
    {
        if (!chess_manifest(to_zero)) {
            uint5_t idx_0 = 0;
            uint5_t idx_1 = 0;

            for (unsigned i = 0; i < 32; ++i) {
                set_accum_block_attributes();
                data[0][idx_0++] = acc;
                if constexpr (num_blocks == 2) {
                    data[1][idx_1++] = acc;
                }
            }
        }
    }

    template <typename T>
    __aie_inline
    C_block_mmac(const vector<T, Elems> &v, int shift = 0) : C_block_mmac(accum_type(v, shift))
    {
    }

    __aie_inline
    void clear(bool to_zero = false)
    {
        zero = to_zero;
    }

    template <typename vector_B_source>
    __aie_inline
    void insert_to_staging(vector_B_source& b, bool b_sign)
    {
        // Disable the static assert to allow loading the row major IFM data to the staging register
        // when the IFM sum is enabled in QDQ kernels.
        // static_assert(vector_B_source::layout == data_layout::column_major,
        //             "B matrix is required to be in column-major layout");

        if constexpr (is_stream_based_tbs_v<vector_B_source> && type_bits_v<TypeB> <= 2) {
            b.pop_to_staging(b_idx, b_sign);
        }
        else {
            if constexpr (type_bits_v<TypeB> <= 2) {
                ::insert_staging(b.pop().unpack_sign(b_sign), b_idx++);
            }
#if __AIE_API_SMALLFP_SUPPORT__
            // float4 case is no different to the default
            else if constexpr (std::is_same_v<TypeB, float6>) {
                b.pop_to_staging(b_idx);
            }
#endif
#if __AIE_API_MX6_SUPPORT__
            else if constexpr (utils::is_one_of_v<TypeB, mx6, mx6b>) {
                b.pop_to_staging(b_idx);
            }
#endif
#if __AIE_API_MXINT_SUPPORT__
            else if constexpr (utils::is_one_of_v<TypeB, mxint8_ebs8, mxint8_ebs16, mxint8_ebs32>) {
                b.pop_to_staging(b_idx);
            }
#endif
#if __AIE_API_MXFP_SUPPORT__
            else if constexpr (utils::is_one_of_v<TypeB, mxfp4, mxfp6, mxfp8>) {
                b.pop_to_staging(b_idx);
            }
#endif
            else {
                ::insert_staging(b.pop(), b_idx++);
            }
        }
    }

    __aie_inline
    accum_type to_accum(unsigned idx = 0) const
    {
        if constexpr (num_blocks == 2) {
            return data[idx & 1][idx / 2];
        } else {
            return data[0][idx];
        }
    }

    __aie_inline
    accum_type to_accum(unsigned block, unsigned idx) const
    {
        return data[block][idx];
    }

    __aie_inline
    operator accum_type() const
    {
        return to_accum();
    }

    template <typename T>
    __aie_inline
    auto to_vector_sign(bool v_sign, int shift = 0, unsigned idx = 0) const
    {
        return to_accum(idx).template to_vector_sign<T>(v_sign, shift);
    }

    template <typename T>
    __aie_inline
    auto to_vector(int shift = 0, unsigned idx = 0) const
    {
        return to_vector_sign<T>(is_signed_v<T>, shift, idx);
    }

    __aie_inline
    indexed_accum_block_type& get_accum_block(unsigned block)
    {
        set_accum_block_attributes();
        return data[block];
    }
};

// AIE4-specific C_block specialization with Ownership = accum_ownership::ref for indexed accumulator blocks
template <typename TypeA, typename TypeB, unsigned AccumBits, unsigned Elems>
struct C_block<TypeA, TypeB, AccumBits, Elems, 1, accum_ownership::ref>
{
    using  accum_tag = accum_tag_for_mul_types<TypeA, TypeB, AccumBits>;
    using accum_type = accum<accum_tag, Elems>;
    using indexed_accum_block_type = accum_block_t<TypeA>;
    using indexed_accum_ref_type = std::remove_reference_t<decltype(std::declval<indexed_accum_block_type&>()[0])>;

    // Proxy stored by value (acts as reference to block[index])
    indexed_accum_ref_type data;
    bool    zero;

    __aie_inline
    C_block(indexed_accum_ref_type data, bool to_zero = false)
        : data(data), zero(to_zero)
    {}

    __aie_inline
    accum_type to_accum() const
    {
        return accum_type(data);
    }

    __aie_inline
    operator accum_type() const
    {
        return to_accum();
    }

    template <typename T>
    __aie_inline
    auto to_vector_sign(bool v_sign, int shift = 0) const
    {
        return to_accum().template to_vector_sign<T>(v_sign, shift);
    }

    template <typename T>
    __aie_inline
    auto to_vector(int shift = 0) const
    {
        return to_vector_sign<T>(is_signed_v<T>, shift);
    }
};

// Helper logical check function used to optimize branch
// code in pipelined loops
static inline auto pipelined_logic_check(bool var)
{
    bool ret;
    if (chess_manifest(var)) {
        ret = true;
    } else if (chess_manifest(!var)) {
        ret = false;
    } else {
        ret = var;
    }
    return ret;
}

} // namespace aie::detail

#include "mmul_8_4.hpp"
#include "mmul_8_8.hpp"
#include "mmul_16_8.hpp"
#include "mmul_16_16.hpp"
#include "mmul_bf16_bf16.hpp"

#include "mmac_4_4.hpp"
#include "mmac_8_8.hpp"
#include "mmac_16_8.hpp"
#if __AIE_ARCH__ == 42
#include "mmac_bf16_bf16.hpp"
#endif
#if __AIE_API_MX6_SUPPORT__ || __AIE_API_MXINT_SUPPORT__ || __AIE_API_MXFP_SUPPORT__
#include "mmac_mx.hpp"
#endif

#include "mmac_8_16.hpp"

#include "mmac_oneshot.hpp"

#undef __aie_relaxed_element_extract

#endif
