// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MUL_ACC32_FP__HPP__
#define __AIE_API_DETAIL_AIE4_MUL_ACC32_FP__HPP__

#include "../utils.hpp"
#include "../broadcast.hpp"

namespace aie::detail {

template <MulMacroOp MulOp, typename T1, typename T2>
struct mul_bits_float_common
{
    template <unsigned Elems>
    using vector_type1 = vector<T1, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T2, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accfloat, Elems>;

    static constexpr unsigned native_elems = 32;

    static constexpr auto get_mul_op()
    {
        if constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_elem_32_conf(args...); };
        if constexpr (MulOp == MulMacroOp::NegMul)  return [](auto &&... args) __aie_inline { return ::negmul_elem_32_conf(args...); };
        if constexpr (MulOp == MulMacroOp::Add_Mul) return [](auto &&... args) __aie_inline { return ::mac_elem_32_conf(args...); };
        if constexpr (MulOp == MulMacroOp::Sub_Mul) return [](auto &&... args) __aie_inline { return ::msc_elem_32_conf(args...); };
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v1, bool v1_sign,
                                 const vector_type2<Elems> &v2, bool v2_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op();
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
        return mul_bits_float_common<MulOp, T2, T1>::run(v, v_sign, a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T2 a,                         bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op();
        constexpr unsigned num_mul = Elems < native_elems ? 1 : Elems / native_elems;

        accum_type<Elems> ret;


        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
            const accum_type<native_elems> tmp = mul_op(v.template grow_extract<native_elems>(idx),
                                                        v_sign,
#if AIE_API_NATIVE && !__AIE_API_NATIVE_FP_BCAST_MULS__
        //FIXME: CR-1239283 - CRVO-9507 only had final fixes applied _after_ r0p46
                                                        broadcast<T2, native_elems>::run(a),
#else
                                                        a,
#endif
                                                        a_sign,
                                                        utils::get_nth<0>(acc.template grow_extract<native_elems>(idx), acc)...,
                                                        utils::get_nth<0>(zero_acc, acc)...,
                                                        sub_mul,
                                                        utils::get_nth<0>(sub_acc, acc)...);

            ret.insert(idx, tmp.template extract<(Elems < native_elems? Elems : native_elems)>(0));
        });

        return ret;
    }

    template <unsigned Elems, unsigned ElemsRef, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(vector_elem_const_ref<T1, ElemsRef> a, bool a_sign,
                                 const vector_type2<Elems> &v,          bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul_bits_float_common<MulOp, T2, T1>::run(v, v_sign, (T1)a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, unsigned ElemsRef, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v,          bool v_sign,
                                 vector_elem_const_ref<T2, ElemsRef> a, bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return mul_bits_float_common<MulOp, T1, T2>::run(v, v_sign, (T2)a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};

template <MulMacroOp MulOp>             struct mul_bits_impl<MulOp, 32,  8,  float8 ,  8,  float8 > : public mul_bits_float_common<MulOp,  float8 ,  float8 > {};
template <MulMacroOp MulOp>             struct mul_bits_impl<MulOp, 32, 16,  float16, 16,  float16> : public mul_bits_float_common<MulOp,  float16,  float16> {};
template <MulMacroOp MulOp>             struct mul_bits_impl<MulOp, 32, 16, bfloat16, 16,  float16> : public mul_bits_float_common<MulOp, bfloat16,  float16> {};
template <MulMacroOp MulOp>             struct mul_bits_impl<MulOp, 32, 16,  float16, 16, bfloat16> : public mul_bits_float_common<MulOp,  float16, bfloat16> {};
template <MulMacroOp MulOp>             struct mul_bits_impl<MulOp, 32, 16, bfloat16, 16, bfloat16> : public mul_bits_float_common<MulOp, bfloat16, bfloat16> {};
template <MulMacroOp MulOp>             struct mul_bits_impl<MulOp, 32, 32,  float  , 32,  float  > : public mul_bits_float_common<MulOp,  float  ,  float  > {};
template <MulMacroOp MulOp, RealElem T> struct mul_bits_impl<MulOp, 32, 32,        T, 32,  float  > : public mul_bits_float_common<MulOp,        T,  float  > {};

template <MulMacroOp MulOp, RealElem T>
struct mul_bits_impl<MulOp, 32, 32, float, 32, T>
{
    template <unsigned Elems>
    using vector_type1 = vector<float, Elems>;
    template <unsigned Elems>
    using vector_type2 = vector<T, Elems>;
    template <unsigned Elems>
    using  accum_type = accum<accfloat, Elems>;

    static constexpr unsigned native_elems = 32;

    using base_impl = mul_bits_impl<MulOp, 32, 32, T, 32, float>;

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
    static accum_type<Elems> run(T a,                          bool a_sign,
                                 const vector_type2<Elems> &v, bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return base_impl::run(v, v_sign, a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v, bool v_sign,
                                 T a,                          bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return base_impl::run(a, a_sign, v, v_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, unsigned ElemsRef, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(vector_elem_const_ref<T, ElemsRef> a, bool a_sign,
                                 const vector_type2<Elems> &v,         bool v_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return base_impl::run(v, v_sign, (T)a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, unsigned ElemsRef, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type<Elems> run(const vector_type1<Elems> &v,         bool v_sign,
                                 vector_elem_const_ref<T, ElemsRef> a, bool a_sign,
                                 bool sub_mul, bool sub_acc,
                                 bool zero_acc, const Acc &... acc)
    {
        return base_impl::run((T)a, a_sign, v, v_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};

// fp16 x fp16 -> fp16
// bf16 x bf16 -> bf16
template <MulMacroOp MulOp, typename T>
    requires(utils::is_one_of_v<T, float16, bfloat16>
             && (MulOp == MulMacroOp::Mul || MulOp == MulMacroOp::NegMul))
struct mul_bits_impl<MulOp, 16, 16,  T, 16,  T>
{
    static constexpr unsigned native_elems = 64u;

    template <unsigned Elems>
    using vector_type = vector<T, Elems>;

    template <unsigned Elems>
    using result_type = vector<T, Elems>;

    static constexpr auto get_mul_op()
    {
        if constexpr (std::is_same_v<T, float16>) {
            if constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_elem_64(args...); };
            if constexpr (MulOp == MulMacroOp::NegMul)  return [](auto &&... args) __aie_inline { return ::negmul_elem_64(args...); };
        }
        else {
            if constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_elem_64b(args...); };
            if constexpr (MulOp == MulMacroOp::NegMul)  return [](auto &&... args) __aie_inline { return ::negmul_elem_64b(args...); };
        }
    }

    template <unsigned Elems, std::same_as<result_type<Elems>>... Acc>
    __aie_inline
    static result_type<Elems> run(const vector_type<Elems> &v1, bool v1_sign,
                                  const vector_type<Elems> &v2, bool v2_sign,
                                  bool /*sub_mul*/, bool /*sub_acc*/,
                                  bool /*zero_acc*/, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op();
        constexpr unsigned num_mul = std::max(1u, Elems / native_elems);

        result_type<Elems> ret;
        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
            result_type<native_elems> tmp = mul_op(v1.template grow_extract<native_elems>(idx),
                                                   v2.template grow_extract<native_elems>(idx));
            ret.insert(idx, tmp.template extract<std::min(Elems, native_elems)>(0));
        });
        return ret;
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static vector_type<Elems> run(T a,                         bool a_sign,
                                  const vector_type<Elems> &v, bool v_sign,
                                  bool sub_mul, bool sub_acc,
                                  bool zero_acc, const Acc &... acc)
    {
        return run(v, v_sign, a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static vector_type<Elems> run(const vector_type<Elems> &v, bool v_sign,
                                  T a,                         bool a_sign,
                                  bool /*sub_mul*/, bool /*sub_acc*/,
                                  bool zero_acc, const Acc &... acc)
    {
        constexpr auto mul_op = get_mul_op();
        constexpr unsigned num_mul = std::max(1u, Elems / native_elems);

        result_type<Elems> ret;
        utils::unroll_times<num_mul>([&](auto idx) __aie_inline {
            result_type<native_elems> tmp = mul_op(v.template grow_extract<native_elems>(idx), a);
            ret.insert(idx, tmp.template extract<std::min(Elems, native_elems)>(0));
        });
        return ret;
    }

    template <unsigned Elems, unsigned ElemsRef, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static vector_type<Elems> run(vector_elem_const_ref<T, ElemsRef> a, bool a_sign,
                                  const vector_type<Elems> &v,          bool v_sign,
                                  bool sub_mul, bool sub_acc,
                                  bool zero_acc, const Acc &... acc)
    {
        return run(v, v_sign, (T)a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }

    template <unsigned Elems, unsigned ElemsRef, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static vector_type<Elems> run(const vector_type<Elems> &v,          bool v_sign,
                                  vector_elem_const_ref<T, ElemsRef> a, bool a_sign,
                                  bool sub_mul, bool sub_acc,
                                  bool zero_acc, const Acc &... acc)
    {
        return run(v, v_sign, (T)a, a_sign, sub_mul, sub_acc, zero_acc, acc...);
    }
};


} // aie::detail
#endif
