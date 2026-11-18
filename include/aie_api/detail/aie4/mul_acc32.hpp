// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MUL_ACC32__HPP__
#define __AIE_API_DETAIL_AIE4_MUL_ACC32__HPP__

#include "../mul.hpp"
#include "../vector.hpp"

namespace aie::detail {

template <MulMacroOp MulOp, typename T1, typename T2>
struct mul_bits_impl<MulOp, 32, 8, T1, 4, T2>
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accum_tag_for_type<T1, 32>, Elems>;

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, T1, utils::get_next_integer_type_t<T2>>::run(v1, v1_sign, v2.unpack(), v2_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(T1 a,                         bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, T1, utils::get_next_integer_type_t<T2>>::run(a, a_sign, v.unpack(), v_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, T1, utils::get_next_integer_type_t<T2>>::run(v, v_sign, a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};

template <MulMacroOp MulOp, unsigned Type1Bits, typename T1, unsigned Type2Bits, typename T2>
struct mul_bits_integral_common
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accum_tag_for_type<T1, 32>, Elems>;

    static constexpr unsigned native_lanes = 32;

    template <unsigned Elems>
    static constexpr auto get_mul_op()
    {
        if constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_elem_32_conf(args...); };
        if constexpr (MulOp == MulMacroOp::NegMul)  return [](auto &&... args) __aie_inline { return ::negmul_elem_32_conf(args...); };
        if constexpr (MulOp == MulMacroOp::Add_Mul) return [](auto &&... args) __aie_inline { return ::mac_elem_32_conf(args...); };
        if constexpr (MulOp == MulMacroOp::Sub_Mul) return [](auto &&... args) __aie_inline { return ::msc_elem_32_conf(args...); };
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op<Elems>();
        constexpr unsigned num_mul = Elems < native_lanes? 1 : Elems / native_lanes;

        accum_type<Elems> ret;

        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
#if __AIE_API_MUL_LANE_MATCH__
            const accum_type<native_lanes> tmp = mul_op(v1.template grow_extract<native_lanes>(idx),
                                                        v1_sign,
                                                        v2.template grow_extract<native_lanes>(idx),
                                                        v2_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_lanes>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);
#else
            const accum_type<native_lanes> tmp = mul_op(v1.template grow_extract<native_lanes>(idx).template grow<native_vector_length_v<T1>>(),
                                                        v1_sign,
                                                        v2.template grow_extract<native_lanes>(idx).template grow<native_vector_length_v<T2>>(),
                                                        v2_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_lanes>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);
#endif
            ret.insert(idx, tmp.template extract<(Elems < native_lanes? Elems : native_lanes)>(0));
        });

        return ret;
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(T1 a,                         bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op<Elems>();
        constexpr unsigned num_mul = Elems < native_lanes? 1 : Elems / native_lanes;

        accum_type<Elems> ret;

        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
#if __AIE_API_MUL_LANE_MATCH__
            const accum_type<native_lanes> tmp = mul_op(v.template grow_extract<native_lanes>(idx),
                                                        v_sign,
                                                        a,
                                                        a_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_lanes>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);
#else
            const accum_type<native_lanes> tmp = mul_op(v.template grow_extract<native_lanes>(idx).template grow<native_vector_length_v<T1>>(),
                                                        v_sign,
                                                        a,
                                                        a_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_lanes>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);
#endif
            ret.insert(idx, tmp.template extract<(Elems < native_lanes? Elems : native_lanes)>(0));
        });

        return ret;
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul_bits_impl<MulOp, 32, Type2Bits, T2, Type1Bits, T1>::run(a, a_sign, v, v_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};

template <MulMacroOp MulOp, typename T1, typename T2> struct mul_bits_impl<MulOp, 32,  8, T1,  8, T2> : public mul_bits_integral_common<MulOp,  8, T1,  8, T2> {};
template <MulMacroOp MulOp, typename T1, typename T2> struct mul_bits_impl<MulOp, 32, 16, T1, 16, T2> : public mul_bits_integral_common<MulOp, 16, T1, 16, T2> {};

template <MulMacroOp MulOp, typename T1, typename T2>
struct mul_bits_impl<MulOp, 32, 16, T1, 8, T2>
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accum_tag_for_type<T1, 32>, Elems>;

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, T1, utils::get_next_integer_type_t<T2>>::run(v1, v1_sign, v2.unpack(), v2_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(T1 a,                         bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, T1, utils::get_next_integer_type_t<T2>>::run(a, a_sign, v.unpack(), v_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, T1, utils::get_next_integer_type_t<T2>>::run(v, v_sign, a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};

template <MulMacroOp MulOp, typename T1, typename T2>
struct mul_bits_impl<MulOp, 32, 8, T1, 16, T2>
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accum_tag_for_type<T1, 32>, Elems>;

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, utils::get_next_integer_type_t<T1>, T2>::run(v1.unpack(), v1_sign, v2, v2_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(T1 a,                         bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, utils::get_next_integer_type_t<T1>, T2>::run(a, a_sign, v, v_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul<MulOp, 32, utils::get_next_integer_type_t<T1>, T2>::run(v.unpack(), v_sign, a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};

}

#endif
