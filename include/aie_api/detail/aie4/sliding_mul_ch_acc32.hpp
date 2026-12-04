// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_SLIDING_MUL_CH_ACC32_HPP__
#define __AIE_API_DETAIL_AIE4_SLIDING_MUL_CH_ACC32_HPP__

#include "../broadcast.hpp"
#include "../compare.hpp"

namespace aie::detail {

template <MulMacroOp MulOp, typename CoeffType, typename DataType>
static constexpr auto get_mul_op()
{
    if constexpr (is_floating_point_v<CoeffType> && is_floating_point_v<DataType>) {
        if      constexpr (MulOp == MulMacroOp::Mul)     return [](auto x,           int /*sgn_x*/, int /*sgn_y*/              ) __aie_inline { return ::mul_convo(x               ); };
        else if constexpr (MulOp == MulMacroOp::Add_Mul) return [](auto x, auto acc, int /*sgn_x*/, int /*sgn_y*/, int zero_acc) __aie_inline { return ::mac_convo(x, acc, zero_acc); };
        else                                             UNREACHABLE_MSG("Unsupported sliding_mul_ch operation");
    }
    else {
        if      constexpr (MulOp == MulMacroOp::Mul)     return [](auto &&... args) __aie_inline { return ::mul_convo(args...); };
        else if constexpr (MulOp == MulMacroOp::Add_Mul) return [](auto &&... args) __aie_inline { return ::mac_convo(args...); };
        else                                             UNREACHABLE_MSG("Unsupported sliding_mul_ch operation");
    }
}

template <unsigned Outputs, unsigned Points, typename CoeffType, typename DataType>
struct sliding_mul_32ch_mmac;

// General 2x4 32ch convo mode is not used in kernels at the moment
// The implementation below is correct but requires additional work in the shuffle_down_rotate
// implementation to handle larger vector sizes (CRVO-12835) and hence is disabled here.
#if 0
template <unsigned Outputs, unsigned Points, typename CoeffType, typename DataType>
struct sliding_mul_32ch_mmac
{
    static constexpr unsigned Channels = 32;
    static constexpr unsigned Lanes = Outputs * Channels;

    using coeff_type   = CoeffType;
    using data_type    = DataType;
    using accum_tag    = accum_tag_for_mul_types<data_type, coeff_type, 32>;
    using accum_type   = accum<accum_tag, Lanes>;
    using accum_type64 = accum<accum_tag, 64>;

    static constexpr unsigned columns_per_mul = 2;
    static constexpr unsigned native_points   = 4;
    static constexpr unsigned         num_mul = utils::ceildiv(Points, native_points);

    template <MulMacroOp MulOp, unsigned N_Coeff, unsigned N_Data, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type run(const vector<coeff_type, N_Coeff> &coeff,
                          unsigned coeff_start,
                          bool coeff_sign,
                          const vector<data_type, N_Data> &data,
                          unsigned data_start,
                          bool data_sign,
                          bool zero_acc,
                          const Acc &... acc)
    {
        constexpr unsigned data_elems  = std::max(N_Data,  256u);
        constexpr unsigned coeff_elems = std::max(N_Coeff, 128u);

        constexpr auto mac_op  = get_mul_op<add_to_op<MulOp>(), coeff_type, data_type>();
        constexpr auto mul_op  = get_mul_op<          MulOp   , coeff_type, data_type>();
        constexpr auto move_op = [](){
            if      constexpr (std::is_same_v<DataType,   int8>) return []() __aie_inline { ::staging_to_matrix_m64x64int8();   };
            else if constexpr (std::is_same_v<DataType,  uint8>) return []() __aie_inline { ::staging_to_matrix_m64x64uint8();  };
            else if constexpr (std::is_same_v<DataType, float8>) return []() __aie_inline { ::staging_to_matrix_m64x64float8(); };
        }();

        // Compiler is unable to hoist this call so it must be called manually by the user. CRVO-13198
        //::set_convo_mode();

        accum_type ret(acc...);

        utils::unroll_for<unsigned, 0, std::max(1u, Lanes / 64)>([&](auto idx_y) __aie_inline {
            accum_type64 tmp;
            auto data_local = shuffle_down_rotate<data_type, data_elems>::run(data.template grow_replicate<data_elems>(),
                                                                              ((data_start + idx_y * columns_per_mul) * Channels) % data_elems).template extract<256>(0);
            vector<data_type, 64> data_tmp;
            data_tmp.insert(0, data_local.template extract<32>(3));
            data_tmp.insert(1, data_local.template extract<32>(4));
            ::set_staging_convo(data_local.template extract<128>(0), data_tmp);
            move_op();
            tmp = mul_op(shuffle_down_rotate<coeff_type, coeff_elems>::run(coeff.template grow_replicate<coeff_elems>(), coeff_start * Channels).template extract<128>(0),
                         utils::get_nth<0>(ret.template grow_extract<64>(idx_y), acc)...,
                         coeff_sign,
                         data_sign,
                         utils::get_nth<0>(zero_acc, acc)...);

            utils::unroll_for<unsigned, 1, num_mul>([&](auto idx) __aie_inline {
                auto data_local = shuffle_down_rotate<data_type, data_elems>::run(data.template grow_replicate<data_elems>(),
                                                                                  ((data_start + (idx_y * columns_per_mul) + (idx * native_points)) * Channels) % data_elems).template extract<256>(0);
                vector<data_type, 64> data_tmp;
                data_tmp.insert(0, data_local.template extract<32>(3));
                data_tmp.insert(1, data_local.template extract<32>(4));
                ::set_staging_convo(data_local.template extract<128>(0), data_tmp);
                move_op();
                tmp = mac_op(shuffle_down_rotate<coeff_type, coeff_elems>::run(coeff.template grow_replicate<coeff_elems>(), (coeff_start + native_points * idx) * Channels).template extract<128>(0),
                             tmp,
                             coeff_sign,
                             data_sign,
                             false);
            });

            if constexpr (Lanes <= 64)
                ret = tmp.template extract<Lanes>(0);
            else
                ret.insert(idx_y, tmp);
        });

        return ret;
    }
};
#endif

template <unsigned Outputs, typename CoeffType, typename DataType>
struct sliding_mul_32ch_mmac<Outputs, 3u, CoeffType, DataType>
{
    static constexpr unsigned Channels = 32;
    static constexpr unsigned Lanes = Outputs * Channels;

    using coeff_type   = CoeffType;
    using data_type    = DataType;
    using accum_tag    = accum_tag_for_mul_types<data_type, coeff_type, 32>;
    using accum_type   = accum<accum_tag, Lanes>;
    using accum_type64 = accum<accum_tag, 64>;

    static constexpr unsigned columns_per_mul = 2;
    static constexpr unsigned native_points   = 3;

    template <MulMacroOp MulOp, unsigned N_Data, typename... Acc> requires((is_accum_v<Acc> && ...))
    __aie_inline
    static accum_type run(const vector<coeff_type, 128> &coeff,
                          unsigned /*coeff_start*/, // required to be 0 as upper 32 lanes of coeff are also required to be zeroed
                          bool coeff_sign,
                          const vector<data_type, N_Data> &data,
                          unsigned data_start, //FIXME: Not handled correctly in shuffle_down_rotate - CRVO-12835
                          bool data_sign,
                          bool zero_acc,
                          const Acc &... acc)
    {
        REQUIRES_MSG(data_start == 0, "Required 2k shuffle support not yet available");
        static_assert(N_Data >= 128, "sliding_mul_ch requires a minimum of 128 data elements");
        constexpr unsigned data_elems = std::max(N_Data, 128u);

        constexpr auto mul_op  = get_mul_op<MulOp, coeff_type, data_type>();
        constexpr auto move_op = [](){
            if      constexpr (std::is_same_v<DataType,   int8>) return []() __aie_inline { ::staging_to_matrix_m64x64int8();   };
            else if constexpr (std::is_same_v<DataType,  uint8>) return []() __aie_inline { ::staging_to_matrix_m64x64uint8();  };
            else if constexpr (std::is_same_v<DataType, float8>) return []() __aie_inline { ::staging_to_matrix_m64x64float8(); };
        }();

#if AIE_API_NATIVE
        bool required_zeros_present = equal<coeff_type, 32>::run(coeff.template extract<32>(3), 
                                                                 zeros<coeff_type, 32>::run());
        RUNTIME_ASSERT(required_zeros_present,
                       "Upper 32 lanes of coeffs are required to be zero");
#endif

        // Compiler is unable to hoist this call so it must be called manually by the user. CRVO-13198
        //::set_convo_mode();

        accum_type ret(acc...);

        utils::unroll_for<unsigned, 0, std::max(1u, Lanes / 64)>([&](auto idx_y) __aie_inline {
            accum_type64 tmp;
            auto data_local = shuffle_down_rotate<data_type, data_elems>::run(data,
                                                                              ((/*data_start +*/ idx_y * columns_per_mul) * Channels) % data_elems)
                                                                              .template extract<128>(0);
            ::set_staging_convo(data_local);
            move_op();
            tmp = mul_op(coeff,
                         utils::get_nth<0>(ret.template grow_extract<64>(idx_y), acc)...,
                         coeff_sign,
                         data_sign,
                         utils::get_nth<0>(zero_acc, acc)...);

            if constexpr (Lanes <= 64)
                ret = tmp.template extract<Lanes>(0);
            else
                ret.insert(idx_y, tmp);
        });

        return ret;
    }
};


template <unsigned Outputs, typename CoeffType, typename DataType>
    requires(utils::is_one_of_v<CoeffType, int8, uint8> && utils::is_one_of_v<DataType, int8, uint8>)
struct sliding_mul_ch_bits_impl<Outputs, 32, 3, 1, 1, 1, 32, 8, 8, CoeffType, DataType> : sliding_mul_32ch_mmac<Outputs, 3, CoeffType, DataType> {};

template <unsigned Outputs>
struct sliding_mul_ch_bits_impl<Outputs, 32, 3, 1, 1, 1, 32, 8, 8, float8, float8> : sliding_mul_32ch_mmac<Outputs, 3, float8, float8> {};

}

#endif


