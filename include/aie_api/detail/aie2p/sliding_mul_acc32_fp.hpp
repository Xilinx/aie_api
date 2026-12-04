// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE2P_SLIDING_MUL_ACC32_FP_HPP__
#define __AIE_API_DETAIL_AIE2P_SLIDING_MUL_ACC32_FP_HPP__

#include <algorithm>

#include "../mul.hpp"
#include "../vector.hpp"

namespace aie::detail {

template <MulMacroOp MulOp, unsigned Lanes, typename CoeffType, typename DataType>
static constexpr auto sliding_mul_accfloat_get_mul_op()
{
    if constexpr (Lanes <= 32) {
        if      constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_elem_32_conf(args..., /*sub_mul=*/0); };
        else if constexpr (MulOp == MulMacroOp::NegMul)  return [](auto &&... args) __aie_inline { return ::negmul_elem_32_conf(args..., /*sub_mul=*/0); };
        else if constexpr (MulOp == MulMacroOp::Add_Mul) return [](auto &&... args) __aie_inline { return ::mac_elem_32_conf(args..., /*sub_mul=*/0, /*sub_acc1=*/0); };
        else if constexpr (MulOp == MulMacroOp::Sub_Mul) return [](auto &&... args) __aie_inline { return ::msc_elem_32_conf(args..., /*sub_mul=*/0, /*sub_acc1=*/0); };
    }
    else if constexpr (Lanes == 64 && std::is_same_v<CoeffType, bfloat16>) {
        if      constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_elem_64_conf(args..., /*sub_mul=*/0); };
        else if constexpr (MulOp == MulMacroOp::NegMul)  return [](auto &&... args) __aie_inline { return ::negmul_elem_64_conf(args..., /*sub_mul=*/0); };
        else if constexpr (MulOp == MulMacroOp::Add_Mul) return [](auto &&... args) __aie_inline { return ::mac_elem_64_conf(args..., /*sub_mul=*/0, /*sub_acc1=*/0); };
        else if constexpr (MulOp == MulMacroOp::Sub_Mul) return [](auto &&... args) __aie_inline { return ::msc_elem_64_conf(args..., /*sub_mul=*/0, /*sub_acc1=*/0); };
    }
}

template <typename T, unsigned Lanes>
static constexpr unsigned lanes_per_mul_v()
{
    if      constexpr (Lanes <= 32) return 32;
    else if constexpr (Lanes == 64) return 64;
}

template <unsigned Lanes, unsigned Points, typename T>
struct sliding_mul_bits_fp_common
{
    using  data_type = T;
    using coeff_type = T;
    using  accum_tag = accum_tag_for_mul_types<data_type, coeff_type, 32>;
    using accum_type = accum<accum_tag, Lanes>;

    static constexpr unsigned   lanes_per_mul = lanes_per_mul_v<T, Lanes>();
    static constexpr unsigned columns_per_mul = 1;
    static_assert(Points >= columns_per_mul);

    template <MulMacroOp MulOp, unsigned N_Coeff, unsigned N_Data, typename... Acc> requires((is_accum_v<Acc> && ...))
    static auto run(const vector<coeff_type, N_Coeff> &coeff,
                    unsigned coeff_start,
                    bool coeff_sign,
                    const vector<data_type, N_Data> &data,
                    unsigned data_start,
                    bool data_sign,
                    bool zero_acc,
                    const Acc &... acc)
    {
        constexpr auto mac_op = sliding_mul_accfloat_get_mul_op<add_to_op<MulOp>(), lanes_per_mul, coeff_type, data_type>();
        constexpr auto mul_op = sliding_mul_accfloat_get_mul_op<             MulOp, lanes_per_mul, coeff_type, data_type>();

        constexpr unsigned data_elems = std::max(N_Data, lanes_per_mul);

        using accum_fp = decltype(accum_type().template grow_extract<lanes_per_mul>(0));

        accum_type ret;

        utils::unroll_for<unsigned, 0, std::max(1u, Lanes / lanes_per_mul)>([&](auto idx_y) __aie_inline {
            const unsigned data_start_local  = (data_start + idx_y * lanes_per_mul) % data_elems;
            const unsigned coeff_start_local = coeff_start % N_Coeff;

            accum_fp tmp;
            vector<data_type, lanes_per_mul> data_local;
            vector<coeff_type, lanes_per_mul> coeff_local;

            coeff_local = broadcast<coeff_type, lanes_per_mul>::run(coeff[coeff_start_local]);
            data_local  = shuffle_down_rotate<data_type, data_elems>::run(data.template grow_replicate<data_elems>(),
                                                                          data_start_local).template extract<lanes_per_mul>(0);

            tmp = mul_op(coeff_local,
                         data_local,
                         utils::get_nth<0>(acc.template grow_extract<lanes_per_mul>(idx_y), acc)...,
                         utils::get_nth<0>(zero_acc, acc)...);

            utils::unroll_for<unsigned, 1, Points / columns_per_mul>([&](auto idx) __aie_inline {
                const unsigned data_start_local  = (data_start + columns_per_mul * idx + idx_y * lanes_per_mul) % data_elems;
                const unsigned coeff_start_local = (coeff_start + columns_per_mul * idx) % N_Coeff;

                coeff_local = broadcast<coeff_type, lanes_per_mul>::run(coeff[coeff_start_local]);
                data_local = shuffle_down_rotate<data_type, data_elems>::run(data.template grow_replicate<data_elems>(),
                                                                             data_start_local)
                                 .template extract<lanes_per_mul>(0);

                tmp = mac_op(coeff_local, data_local, tmp, false);
            });

            if constexpr (Lanes <= lanes_per_mul)
                ret = tmp.template extract<Lanes>(0);
            else
                ret.insert(idx_y, tmp);
        });

        return ret;
    }
};

template <unsigned Lanes, unsigned Points>
struct sliding_mul_bits_impl<Lanes, Points, 1, 1, 1, 32, 16, 16, bfloat16, bfloat16> : sliding_mul_bits_fp_common<Lanes, Points, bfloat16> {};
#if __AIE_API_FP16_SUPPORT__
template <unsigned Lanes, unsigned Points>
struct sliding_mul_bits_impl<Lanes, Points, 1, 1, 1, 32, 16, 16, float16, float16> : sliding_mul_bits_fp_common<Lanes, Points, float16> {};
#endif
template <unsigned Lanes, unsigned Points>
struct sliding_mul_bits_impl<Lanes, Points, 1, 1, 1, 32, 32, 32, float, float> : sliding_mul_bits_fp_common<Lanes, Points, float> {};

#if __AIE_ARCH__ == 22

template <typename T, unsigned Elems>
    requires(utils::is_one_of_v<T, float8, bfloat8>)
__aie_inline
accum<accfloat, Elems> fp8_sliding_mul_scalar(vector<T, Elems> a, T b) __AIE_API_WORKAROUND_CRVO_13488__
{
    constexpr unsigned num_ops = std::max(1u, Elems / 8u);

    accum<accfloat, Elems> res;
    vector<T, 64> zero_v = zeros<T, 64>::run();
    vector<T, 64> b_diag = ::sel(zero_v, broadcast<T, 64>::run(b), 0x8040201008040201ull);

    utils::unroll_times<num_ops>([&](unsigned idx) __aie_inline {
        auto a_tmp = ::sel(zero_v, a.template grow_extract<64>(idx / 8), 255ull << (8 * (idx % 8)));
        accum<accfloat, 64> tmp = ::mul_8x8_8x8(a_tmp, b_diag);
        res.insert(idx, tmp.template extract<8>(idx % 8));
    });

    return res.template extract<Elems>(0);
}

template <typename T, unsigned Elems>
    requires(utils::is_one_of_v<T, float8, bfloat8>)
__aie_inline
accum<accfloat, Elems> fp8_sliding_mac_scalar(vector<T, Elems> a, T b, accum<accfloat, Elems> acc)
{
    accum<accfloat, Elems> mul_result = fp8_sliding_mul_scalar(a, b);

    accum<accfloat, Elems> res;
    constexpr unsigned chunk = 32;
    constexpr unsigned num_chunks = std::max(1u, Elems / chunk);

    utils::unroll_times<num_chunks>([&](unsigned idx) __aie_inline {
        accum<accfloat, chunk> a1 = acc.template extract<chunk>(idx);
        accum<accfloat, chunk> a2 = mul_result.template extract<chunk>(idx);
        accum<accfloat, chunk> s  = ::add_conf(a1, a2, false, 0, 0);
        res.insert(idx, s);
    });

    return res;
}

template <unsigned Lanes, unsigned Points, typename T>
struct sliding_mul_bits_fp8_common
{
    static_assert(utils::is_one_of_v<T, float8, bfloat8>);

    using  data_type = T;
    using coeff_type = T;
    using  accum_tag = accfloat;
    using accum_type = accum<accum_tag, Lanes>;

    static constexpr unsigned   lanes_per_mul = 64;
    static constexpr unsigned columns_per_mul = 1;
    static_assert(Points >= columns_per_mul);

    template <MulMacroOp MulOp, unsigned N_Coeff, unsigned N_Data, typename... Acc> requires((is_accum_v<Acc> && ...))
    static auto run(const vector<coeff_type, N_Coeff> &coeff,
                    unsigned coeff_start,
                    bool coeff_sign,
                    const vector<data_type, N_Data> &data,
                    unsigned data_start,
                    bool data_sign,
                    bool zero_acc,
                    const Acc &... acc)
    {
        constexpr unsigned data_elems = std::max(N_Data, lanes_per_mul);

        using accum_local = accum<accum_tag, lanes_per_mul>;

        accum_type ret;

        utils::unroll_for<unsigned, 0, std::max(1u, Lanes / lanes_per_mul)>([&](auto idx_y) __aie_inline {
            const unsigned data_start_local  = (data_start + idx_y * lanes_per_mul) % data_elems;
            const unsigned coeff_start_local = coeff_start % N_Coeff;

            vector<data_type, lanes_per_mul> data_local;

            data_local = shuffle_down_rotate<data_type, data_elems>::run(data.template grow_replicate<data_elems>(),
                                                                         data_start_local).template extract<lanes_per_mul>(0);

            const coeff_type coeff_val0 = coeff[coeff_start_local];
            accum_local tmp;
            if constexpr (sizeof...(Acc) == 0) {
                tmp = fp8_sliding_mul_scalar(data_local, coeff_val0);
            } else {
                if (zero_acc) {
                    tmp = fp8_sliding_mul_scalar(data_local, coeff_val0);
                } else {
                    tmp = fp8_sliding_mac_scalar(data_local, coeff_val0,
                              utils::get_nth<0>(acc.template grow_extract<lanes_per_mul>(idx_y), acc)...);
                }
            }

            utils::unroll_for<unsigned, 1, Points / columns_per_mul>([&](auto idx) __aie_inline {
                const unsigned data_start_local  = (data_start + columns_per_mul * idx + idx_y * lanes_per_mul) % data_elems;
                const unsigned coeff_start_local = (coeff_start + columns_per_mul * idx) % N_Coeff;

                data_local = shuffle_down_rotate<data_type, data_elems>::run(data.template grow_replicate<data_elems>(),
                                                                             data_start_local)
                                 .template extract<lanes_per_mul>(0);

                const coeff_type coeff_val = coeff[coeff_start_local];
                tmp = fp8_sliding_mac_scalar(data_local, coeff_val, tmp);
            });

            if constexpr (Lanes <= lanes_per_mul)
                ret = tmp.template extract<Lanes>(0);
            else
                ret.insert(idx_y, tmp);
        });

        return ret;
    }
};

#if __AIE_API_FP8_SUPPORT__
template <unsigned Lanes, unsigned Points>
struct sliding_mul_bits_impl<Lanes, Points, 1, 1, 1, 32, 8, 8, float8, float8>
    : sliding_mul_bits_fp8_common<Lanes, Points, float8> {};
#endif

#if __AIE_API_BF8_SUPPORT__
template <unsigned Lanes, unsigned Points>
struct sliding_mul_bits_impl<Lanes, Points, 1, 1, 1, 32, 8, 8, bfloat8, bfloat8>
    : sliding_mul_bits_fp8_common<Lanes, Points, bfloat8> {};
#endif

#endif // __AIE_ARCH__ == 22

} // namespace aie::detail

#endif
