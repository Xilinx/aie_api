// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_ADD_ACCUM__HPP__
#define __AIE_API_DETAIL_AIE4_ADD_ACCUM__HPP__

#include <algorithm>

#include "../add.hpp"
#include "../utils.hpp"
#include "../vector.hpp"

namespace aie::detail {

template <AccumElemBaseType AccumTag, unsigned Elems, AddSubOperation Op>
struct add_sub_accum_bits_impl_common
{
    template <unsigned Elems2 = Elems>
    using  accum_type = accum<AccumTag, Elems2>;

    __aie_inline
    static accum_type<> run(const accum_type<> &acc1, bool zero_acc1, const accum_type<> &acc2)
    {
        constexpr unsigned native_elems = 1024 / accum_type<>::value_bits();
        constexpr unsigned num_adds = std::max(1u, accum_type<>::bits() / 1024);

        if constexpr (accum_type<>::bits() <= 1024) {
            accum_type<native_elems> tmp;

            tmp = ::add_conf(acc2.template grow<native_elems>(),
                             acc1.template grow<native_elems>(), zero_acc1,
                             Op == AddSubOperation::Sub, 0);

            return tmp.template extract<Elems>(0);
        }
        else {
            accum_type<> ret;

            utils::unroll_times<num_adds>([&](auto idx){
                ret.template insert<native_elems>(idx, ::add_conf(acc2.template extract<native_elems>(idx),
                                                                  acc1.template extract<native_elems>(idx), zero_acc1,
                                                                  Op == AddSubOperation::Sub, 0));
            });

            return ret;
        }
    }
};

template <AccumElemBaseType AccumTag, unsigned Elems, AddSubOperation Op>
struct add_sub_accum_bits_impl_complex_common
{
    template <unsigned Elems2 = Elems>
    using accum_type = accum<AccumTag, Elems2>;

    using real_tag  = acc64;
    using base_impl = add_sub_accum_bits_impl_common<real_tag, Elems * 2, Op>;

    __aie_inline
    static accum_type<> run(const accum_type<> &acc1, bool zero_acc1, const accum_type<> &acc2)
    {
        return base_impl::run(acc1.template cast_to<real_tag>(), zero_acc1,
                              acc2.template cast_to<real_tag>()           ).template cast_to<AccumTag>();
    }
};

template <unsigned AccumBits, unsigned TypeBits, typename T, unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl_common
{
    using vector_type = vector<T, Elems>;

    template <unsigned Elems2 = Elems>
    using  accum_type = accum<accum_tag_for_type<T, AccumBits>, Elems2>;

    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, const vector_type &v)
    {
        constexpr unsigned native_elems = 1024 / accum_type<>::value_bits();
        constexpr unsigned num_adds = std::max(1u, accum_type<>::bits() / 1024);

        if constexpr (accum_type<>::bits() <= 1024) {
            accum_type<native_elems> tmp;

            accum_type<native_elems> acc2;

            if constexpr (type_bits_v<T> * native_elems <= 1024)
                acc2.from_vector(v.template grow<native_elems>());
            else
                acc2 = accum_type<Elems>(v).template grow<native_elems>();

            tmp = ::add_conf(acc2, acc.template grow<native_elems>(), zero_acc, Op == AddSubOperation::Sub, 0);

            return tmp.template extract<Elems>(0);
        }
        else {
            accum_type<> ret;

            utils::unroll_times<num_adds>([&](auto idx){
                ret.template insert<native_elems>(idx, ::add_conf(accum_type<native_elems>(v.template extract<native_elems>(idx)),
                                                                  acc.template extract<native_elems>(idx), zero_acc,
                                                                  Op == AddSubOperation::Sub, 0));
            });

            return ret;
        }
    }

    template <unsigned Elems2>
    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, vector_elem_const_ref<T, Elems2> a)
    {
        return run(acc, zero_acc, broadcast<T, Elems>::run(a));
    }

    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, const T &a)
    {
        return run(acc, zero_acc, broadcast<T, Elems>::run(a));
    }
};

template <unsigned TypeBits, typename T, unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl_complex_common
{
    using vector_type      = vector<T, Elems>;
    using real_elem_type   = utils::get_complex_component_type_t<T>;

    static constexpr unsigned AccumBits = 64;

    using complex_tag = accum_tag_for_type<T, AccumBits>;
    using real_tag    = acc64;
    using base_impl   = add_sub_accum_vector_bits_impl_common<AccumBits, TypeBits, real_elem_type, Elems * 2, Op>;

    template <unsigned Elems2 = Elems>
    using accum_type = accum<complex_tag, Elems2>;

    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, const vector_type &v)
    {
        return base_impl::run(acc.template cast_to<real_tag>(), zero_acc,
                              v.template cast_to<real_elem_type>()      ).template cast_to<complex_tag>();
    }

    template <unsigned Elems2>
    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, vector_elem_const_ref<T, Elems2> a)
    {
        return run(acc, zero_acc, broadcast<T, Elems>::run(a));
    }

    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, const T &a)
    {
        return run(acc, zero_acc, broadcast<T, Elems>::run(a));
    }
};

template <typename T, unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl_float_common
{
    using vector_type = vector<T, Elems>;
    using   accum_tag = accfloat;
    template <unsigned Elems2 = Elems>
    using  accum_type = accum<accum_tag, Elems2>;

    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, const vector_type &v)
    {
        using base_op = add_sub_accum_bits_impl<accfloat, Elems, Op>;

        return base_op::run(acc, zero_acc, accum_type<>(v));
    }

    template <unsigned Elems2>
    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, vector_elem_const_ref<T, Elems2> a)
    {
        return run(acc, zero_acc, broadcast<T, Elems>::run(a));
    }

    __aie_inline
    static accum_type<> run(const accum_type<> &acc, bool zero_acc, const T &a)
    {
        return run(acc, zero_acc, broadcast<T, Elems>::run(a));
    }
};


template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_bits_impl<acc32, Elems, Op>    : public add_sub_accum_bits_impl_common<acc32, Elems, Op> {};

template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_bits_impl<acc64, Elems, Op>    : public add_sub_accum_bits_impl_common<acc64, Elems, Op> {};

#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_bits_impl<cacc64, Elems, Op>   : public add_sub_accum_bits_impl_complex_common<cacc64, Elems, Op> {};
#endif

template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_bits_impl<accfloat, Elems, Op> : public add_sub_accum_bits_impl_common<accfloat, Elems, Op> {};


template <unsigned TypeBits, typename T, unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl<32, TypeBits, T, Elems, Op>   : public add_sub_accum_vector_bits_impl_common<32, TypeBits, T, Elems, Op> {};

template <unsigned TypeBits, typename T, unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl<64, TypeBits, T, Elems, Op>   : public add_sub_accum_vector_bits_impl_common<64, TypeBits, T, Elems, Op> {};

template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl<64, 32, cint16,   Elems, Op>  : public add_sub_accum_vector_bits_impl_complex_common<32, cint16, Elems, Op> {};

template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl<64, 64, cint32,   Elems, Op> : public add_sub_accum_vector_bits_impl_complex_common<64, cint32, Elems, Op> {};

template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl<32, 16, bfloat16, Elems, Op>  : public add_sub_accum_vector_bits_impl_float_common<bfloat16, Elems, Op> {};

template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl<32, 16, float16,  Elems, Op>  : public add_sub_accum_vector_bits_impl_float_common<float16,  Elems, Op> {};

template <unsigned Elems, AddSubOperation Op>
struct add_sub_accum_vector_bits_impl<32, 32, float,    Elems, Op>  : public add_sub_accum_vector_bits_impl_float_common<float,    Elems, Op> {};

}

#endif
