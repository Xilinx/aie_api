// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MUL_ACC64__HPP__
#define __AIE_API_DETAIL_AIE4_MUL_ACC64__HPP__

#include <algorithm>

#include "../accum.hpp"
#include "../vector.hpp"
#include "../conj.hpp"
#include "../interleave.hpp"

namespace aie::detail {

template <MulMacroOp MulOp, unsigned Type1Bits, RealElem T1, bool UnpackT1, unsigned Type2Bits, RealElem T2, bool UnpackT2>
struct mul_bits_unpack_common
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accum_tag_for_type<T1, 64>, Elems>;

    template <typename U>
    using next_type_t = utils::get_next_integer_type_t<U>;
    using base_impl   = std::conditional_t<UnpackT1, std::conditional_t<UnpackT2, mul<MulOp, 64, next_type_t<T1>, next_type_t<T2>>,
                                                                                  mul<MulOp, 64, next_type_t<T1>,             T2 >>,
                                                     std::conditional_t<UnpackT2, mul<MulOp, 64,             T1 , next_type_t<T2>>,
                                                                                  mul<MulOp, 64,             T1 ,             T2 >>>;

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        auto tmp1 = [&](auto v, bool v_sign){ if constexpr (UnpackT1) return v.unpack_sign(v_sign); else return v; }(v1, v1_sign);
        auto tmp2 = [&](auto v, bool v_sign){ if constexpr (UnpackT2) return v.unpack_sign(v_sign); else return v; }(v2, v2_sign);

        return base_impl::run(tmp1, v1_sign, tmp2, v2_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(T1 a,                         bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        auto tmp = [&](auto v, bool v_sign){ if constexpr (UnpackT2) return v.unpack_sign(v_sign); else return v; }(v, v_sign);

        return base_impl::run(a, a_sign, tmp, v_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        auto tmp = [&](auto v, bool v_sign){ if constexpr (UnpackT1) return v.unpack_sign(v_sign); else return v; }(v, v_sign);

        return base_impl::run(tmp, v_sign, a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};

template <MulMacroOp MulOp, RealElem T1, RealElem T2> struct mul_bits_impl<MulOp, 64, 16, T1,  8, T2> : public mul_bits_unpack_common<MulOp, 16, T1, true,  8, T2,  true> {};
template <MulMacroOp MulOp, RealElem T1, RealElem T2> struct mul_bits_impl<MulOp, 64,  8, T1, 16, T2> : public mul_bits_unpack_common<MulOp,  8, T1, true, 16, T2,  true> {};
template <MulMacroOp MulOp, RealElem T1, RealElem T2> struct mul_bits_impl<MulOp, 64, 16, T1, 16, T2> : public mul_bits_unpack_common<MulOp, 16, T1, true, 16, T2, false> {};

template <MulMacroOp MulOp, RealElem T1, RealElem T2>
struct mul_bits_impl<MulOp, 64, 32, T1, 16, T2>
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accum_tag_for_type<T1, 64>, Elems>;

    static constexpr unsigned native_elems = 16;

    template <unsigned Elems>
    static constexpr auto get_mul_op()
    {
        if constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_elem_16_conf(args...); };
        if constexpr (MulOp == MulMacroOp::NegMul)  return [](auto &&... args) __aie_inline { return ::negmul_elem_16_conf(args...); };
        if constexpr (MulOp == MulMacroOp::Add_Mul) return [](auto &&... args) __aie_inline { return ::mac_elem_16_conf(args...); };
        if constexpr (MulOp == MulMacroOp::Sub_Mul) return [](auto &&... args) __aie_inline { return ::msc_elem_16_conf(args...); };
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op<Elems>();
        constexpr unsigned num_mul = Elems < native_elems ? 1 : Elems / native_elems;

        accum_type<Elems> ret;

        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
            const accum_type<native_elems> tmp = mul_op(v1.template grow_extract<native_elems>(idx),
                                                        v1_sign,
                                                        v2.template grow_extract<native_elems>(idx),
                                                        v2_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_elems>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);
            ret.insert(idx, tmp.template extract<(Elems < native_elems? Elems : native_elems)>(0));
        });

        return ret;
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(T1 a,                         bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr unsigned elems = std::max(Elems, native_elems);
        return run(broadcast<T1, elems>::run(a), a_sign, v.template grow<elems>(), v_sign, sub_mul, sub_acc, zero_acc, acc...).template extract<Elems>(0);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op<Elems>();
        constexpr unsigned num_mul = Elems < native_elems? 1 : Elems / native_elems;

        accum_type<Elems> ret;

        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
            const accum_type<native_elems> tmp = mul_op(v.template grow_extract<16>(idx),
                                                        v_sign,
                                                        a,
                                                        a_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_elems>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);
            ret.insert(idx, tmp.template extract<(Elems < native_elems? Elems : native_elems)>(0));
        });

        return ret;
    }
};

template <MulMacroOp MulOp, RealElem T1, RealElem T2>
struct mul_bits_impl<MulOp, 64, 16, T1, 32, T2>
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accum_tag_for_type<T1, 64>, Elems>;

    using base_impl = mul_bits_impl<MulOp, 64, 32, T2, 16, T1>;

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return base_impl::run(v2, v2_sign, v1, v1_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(T1 a,                         bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return base_impl::run(v, v_sign, a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return base_impl::run(a, a_sign, v, v_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};

template <MulMacroOp MulOp, RealElem T1, RealElem T2>
struct mul_bits_impl<MulOp, 64, 32, T1, 32, T2>
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accum_tag_for_type<T1, 64>, Elems>;

    static constexpr unsigned native_elems = 16;

    template <unsigned Elems>
    static constexpr auto get_mul_op()
    {
        if constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_elem_16_conf(args...); };
        if constexpr (MulOp == MulMacroOp::NegMul)  return [](auto &&... args) __aie_inline { return ::negmul_elem_16_conf(args...); };
        if constexpr (MulOp == MulMacroOp::Add_Mul) return [](auto &&... args) __aie_inline { return ::mac_elem_16_conf(args...); };
        if constexpr (MulOp == MulMacroOp::Sub_Mul) return [](auto &&... args) __aie_inline { return ::msc_elem_16_conf(args...); };
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op<Elems>();
        constexpr unsigned num_mul = Elems < native_elems ? 1 : Elems / native_elems;

        accum_type<Elems> ret;

        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
            const accum_type<native_elems> tmp = mul_op(v1.template grow_extract<native_elems>(idx),
                                                        v1_sign,
                                                        v2.template grow_extract<native_elems>(idx),
                                                        v2_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_elems>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);
            ret.insert(idx, tmp.template extract<(Elems < native_elems? Elems : native_elems)>(0));
        });

        return ret;
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(T1 a,                         bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr unsigned elems = std::max(Elems, native_elems);
        return run(broadcast<T1, elems>::run(a), a_sign, v.template grow<elems>(), v_sign, sub_mul, sub_acc, zero_acc, acc...).template extract<Elems>(0);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op<Elems>();
        constexpr unsigned num_mul = Elems < native_elems? 1 : Elems / native_elems;

        accum_type<Elems> ret;

        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
            const accum_type<native_elems> tmp = mul_op(v.template grow_extract<16>(idx),
                                                        v_sign,
                                                        a,
                                                        a_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_elems>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);
            ret.insert(idx, tmp.template extract<(Elems < native_elems? Elems : native_elems)>(0));
        });

        return ret;
    }
};

}

#endif
