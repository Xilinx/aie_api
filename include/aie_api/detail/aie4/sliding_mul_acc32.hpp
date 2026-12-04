// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_SLIDING_MUL_ACC32_HPP__
#define __AIE_API_DETAIL_AIE4_SLIDING_MUL_ACC32_HPP__

#include <algorithm>

#include "../mul.hpp"
#include "../vector.hpp"
#include "../shuffle.hpp"
#include "../filter.hpp"
#include "../utils.hpp"
#include "../vector_accum_cast.hpp"

namespace aie::detail {

template <MulMacroOp MulOp, unsigned Lanes, int DataStep, typename CoeffType, typename DataType>
static constexpr auto get_mul_op()
{
    if constexpr (MulOp == MulMacroOp::Mul || MulOp == MulMacroOp::NegMul)
        return [](auto v1, bool v1_sign, auto v2, bool v2_sign) __aie_inline { return mul<MulOp, 32, DataType, CoeffType>::run(v1, v1_sign, v2, v2_sign, false); };
    if constexpr (MulOp == MulMacroOp::Add_Mul || MulOp == MulMacroOp::Sub_Mul)
        return [](auto v1, bool v1_sign, auto v2, bool v2_sign, auto acc, bool zero_acc) __aie_inline { return mul<MulOp, 32, DataType, CoeffType>::run(v1, v1_sign, v2, v2_sign, false, false, zero_acc, acc); };
}

template <unsigned Lanes, unsigned Points, unsigned CoeffTypeBits, unsigned DataTypeBits, typename CoeffType, typename DataType>
    requires ((CoeffTypeBits == 8 || CoeffTypeBits == 16) && (DataTypeBits == CoeffTypeBits))
struct sliding_mul_bits_impl<Lanes, Points, 1, 1, 1, 32, CoeffTypeBits, DataTypeBits, CoeffType, DataType>
{
    using coeff_type   = CoeffType;
    using data_type    = DataType;
    using accum_tag    = accum_tag_for_mul_types<data_type, coeff_type, 32>;
    using accum_type   = accum<accum_tag, Lanes>;
    using accum_type32 = accum<accum_tag, 32>;

    static constexpr unsigned   lanes_per_mul = 32;
    static constexpr unsigned columns_per_mul = 1;
    static constexpr unsigned         num_mul = Points / columns_per_mul;
    static_assert(Points >= columns_per_mul);
    static_assert(Points % columns_per_mul == 0);

    static constexpr unsigned native_data_elems = native_vector_length_v<data_type>;

    template <typename T, unsigned Elems, unsigned OutElems = Elems>
    static auto prepare_data(vector<T, Elems> input, unsigned offset)
    {
        constexpr unsigned native_shuffle_elems = 512 / DataTypeBits;

        // Avoid 1024b shuffle_down_rotate where possible
        if constexpr (Elems < native_shuffle_elems) {
            auto tmp = shuffle_down_rotate<T, native_shuffle_elems>::run(input.template grow_replicate<native_shuffle_elems>(), offset);
            return tmp.template extract<OutElems>(0);
        }
        else {
            return shuffle_down_rotate<T, Elems>::run(input, offset).template extract<OutElems>(0);
        }
    };

    template <MulMacroOp MulOp, unsigned N_Coeff, unsigned N_Data, typename... Acc> requires(is_accum_v<Acc> && ...)
    __aie_inline
    static accum_type run(const vector<coeff_type, N_Coeff> &coeff,
                          unsigned                           coeff_start,
                          bool                               coeff_sign,
                          const vector<data_type, N_Data>   &data,
                          unsigned                           data_start,
                          bool                               data_sign,
                          bool                               zero_acc,
                          const Acc &...                     acc)
    {
        constexpr unsigned data_elems = N_Data;

        data_start = data_start % N_Data;

        constexpr auto mac_op = get_mul_op<add_to_op<MulOp>(), lanes_per_mul, 1, coeff_type, data_type>();
        constexpr auto mul_op = get_mul_op<MulOp,              lanes_per_mul, 1, coeff_type, data_type>();

        accum_type ret(acc...);

        utils::unroll_for<unsigned, 0, std::max(1u, Lanes / lanes_per_mul)>([&](auto idx_y) __aie_inline {
            accum_type32 tmp;

            const unsigned  data_start_local = (data_start + idx_y * lanes_per_mul) % data_elems;
            const unsigned coeff_start_local = coeff_start % N_Coeff;

            auto  data_local = prepare_data<data_type, N_Data, lanes_per_mul>(data, data_start_local);
#if AIE_API_NATIVE
            //FIXME: CRVO-11846
            auto coeff_local = broadcast<coeff_type, lanes_per_mul>::run(coeff[coeff_start_local]);
#else
            auto coeff_local = coeff[coeff_start_local];
#endif

            tmp = mul_op(data_local,   data_sign,
                         coeff_local, coeff_sign,
                         utils::get_nth<0>(ret.template grow_extract<lanes_per_mul>(idx_y), acc)...,
                         utils::get_nth<0>(zero_acc, acc)...);

             utils::unroll_for<unsigned, 1, num_mul>([&](auto idx) __aie_inline {
                const unsigned data_start_local  =  (data_start + columns_per_mul * idx + idx_y * lanes_per_mul) % data_elems;
                const unsigned coeff_start_local = (coeff_start + columns_per_mul * idx) % N_Coeff;

                auto  data_local = prepare_data<data_type, N_Data, lanes_per_mul>(data, data_start_local);
#if AIE_API_NATIVE
                //FIXME: CRVO-11846
                auto coeff_local = broadcast<coeff_type, lanes_per_mul>::run(coeff[coeff_start_local]);
#else
                auto coeff_local = coeff[coeff_start_local];
#endif

                tmp = mac_op(data_local,   data_sign,
                             coeff_local, coeff_sign,
                             tmp, false);
            });

            if constexpr (Lanes <= lanes_per_mul)
                ret = tmp.template extract<Lanes>(0);
            else
                ret.insert(idx_y, tmp);
        });

        return ret;
    }
};

template <unsigned Lanes, unsigned Points, unsigned CoeffTypeBits, unsigned DataTypeBits, typename CoeffType, typename DataType>
    requires ((CoeffTypeBits == 8 || CoeffTypeBits == 16) && (DataTypeBits != CoeffTypeBits))
struct sliding_mul_bits_impl<Lanes, Points, 1, 1, 1, 32, CoeffTypeBits, DataTypeBits, CoeffType, DataType>
{
    using impl_type = sliding_mul_bits_impl<Lanes, Points, 1, 1, 1, 32, 16, 16, CoeffType, DataType>;

    using accum_type = typename impl_type::accum_type;
    using coeff_type = typename impl_type::coeff_type;
    using data_type  = typename impl_type::data_type;

    template <MulMacroOp MulOp, unsigned N_Coeff, unsigned N_Data, typename... Acc> requires(is_accum_v<Acc> && ...)
    __aie_inline
    static accum_type run(const vector<coeff_type, N_Coeff> &coeff,
                          unsigned                           coeff_start,
                          bool                               coeff_sign,
                          const vector<data_type, N_Data>   &data,
                          unsigned                           data_start,
                          bool                               data_sign,
                          bool                               zero_acc,
                          const Acc &...                     acc)
    {
        if constexpr (CoeffTypeBits == 8)
        {
            return impl_type::template run<MulOp, N_Coeff, N_Data, Acc...>(coeff.unpack(), coeff_start, coeff_sign,
                                                                           data,            data_start,  data_sign,
                                                                           zero_acc, acc...);
        }
        else
        {
            return impl_type::template run<MulOp, N_Coeff, N_Data, Acc...>(coeff,          coeff_start, coeff_sign,
                                                                           data.unpack(),   data_start,  data_sign,
                                                                           zero_acc, acc...);
        }
    }
};

}

#endif
