// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_EMULATED_MUL_INTRINSICS__HPP__
#define __AIE_API_DETAIL_AIE4_EMULATED_MUL_INTRINSICS__HPP__

#include "../accum.hpp"
#include "../vector.hpp"

namespace aie::emulated {

template <typename T1, typename T2>
    requires(aie::detail::utils::is_one_of_v<T1, int8, uint8> && aie::detail::utils::is_one_of_v<T2, int8, uint8>)
__aie_inline
aie::accum<acc32, 64> mac_conv_8x8_8ch_conf(aie::vector<T1, 128> a, bool a_sign,
                                            aie::vector<T2, 64>  b, bool b_sign,
                                            aie::accum<acc32, 64> acc, bool zero_acc,
                                            bool shift16, bool sub_mul, bool sub_acc1)
{
    STATIC_ASSERT_CONSTANT_EXPRESSION(shift16 == 0, "shift16 not supported on AIE4 and is required to be false");

    aie::accum<acc32, 32> acc_upper, acc_lower;

#if __AIE_API_MUL_LANE_MATCH__
    constexpr auto shft_8ch = [](aie::vector<T1, 128> v, unsigned s)  __aie_inline {
        aie::vector<T1, 64> r = ::shift_bytes(v.template extract<64>(0), v.template extract<64>(1), s * 8);
        return r.template extract<32>(0);
    };
    constexpr auto bcast = [](aie::vector<T2, 64> v, unsigned idx) __aie_inline {
        aie::vector<int32, 16> r = ::broadcast_elem_s64(v.template cast_to<int32>(), idx);
        return r.template extract<8>(0).template cast_to<T2>();
    };

    acc_upper = ::mac_elem_32_conf(a.template extract<32>(0), a_sign, bcast(b, 0), b_sign, acc.template extract<32>(0), zero_acc, sub_mul, sub_acc1);
#else
    constexpr auto shft_8ch = [](aie::vector<T1, 128> v, unsigned s)  __aie_inline { return ::shift_bytes(v.template extract<64>(0), v.template extract<64>(1), s * 8); };
    constexpr auto bcast    = [](aie::vector<T2, 64> v, unsigned idx) __aie_inline { return aie::vector<int32,16>(::broadcast_elem_s64(v.template cast_to<int32>(), idx)).template cast_to<T2>(); };

    acc_upper = ::mac_elem_32_conf(a.template extract<64>(0), a_sign, bcast(b, 0), b_sign, acc.template extract<32>(0), zero_acc, sub_mul, sub_acc1);
#endif

    acc_upper = ::mac_elem_32_conf(shft_8ch(a,  1),           a_sign, bcast(b, 1), b_sign, acc_upper,                   false,    sub_mul, false);
    acc_upper = ::mac_elem_32_conf(shft_8ch(a,  2),           a_sign, bcast(b, 2), b_sign, acc_upper,                   false,    sub_mul, false);
    acc_upper = ::mac_elem_32_conf(shft_8ch(a,  3),           a_sign, bcast(b, 3), b_sign, acc_upper,                   false,    sub_mul, false);
    acc_upper = ::mac_elem_32_conf(shft_8ch(a,  4),           a_sign, bcast(b, 4), b_sign, acc_upper,                   false,    sub_mul, false);
    acc_upper = ::mac_elem_32_conf(shft_8ch(a,  5),           a_sign, bcast(b, 5), b_sign, acc_upper,                   false,    sub_mul, false);
    acc_upper = ::mac_elem_32_conf(shft_8ch(a,  6),           a_sign, bcast(b, 6), b_sign, acc_upper,                   false,    sub_mul, false);
    acc_upper = ::mac_elem_32_conf(shft_8ch(a,  7),           a_sign, bcast(b, 7), b_sign, acc_upper,                   false,    sub_mul, false);

    acc_lower = ::mac_elem_32_conf(shft_8ch(a,  4),           a_sign, bcast(b, 0), b_sign, acc.template extract<32>(1), zero_acc, sub_mul, sub_acc1);
    acc_lower = ::mac_elem_32_conf(shft_8ch(a,  5),           a_sign, bcast(b, 1), b_sign, acc_lower,                   false,    sub_mul, false);
    acc_lower = ::mac_elem_32_conf(shft_8ch(a,  6),           a_sign, bcast(b, 2), b_sign, acc_lower,                   false,    sub_mul, false);
    acc_lower = ::mac_elem_32_conf(shft_8ch(a,  7),           a_sign, bcast(b, 3), b_sign, acc_lower,                   false,    sub_mul, false);
    acc_lower = ::mac_elem_32_conf(shft_8ch(a,  8),           a_sign, bcast(b, 4), b_sign, acc_lower,                   false,    sub_mul, false);
    acc_lower = ::mac_elem_32_conf(shft_8ch(a,  9),           a_sign, bcast(b, 5), b_sign, acc_lower,                   false,    sub_mul, false);
    acc_lower = ::mac_elem_32_conf(shft_8ch(a, 10),           a_sign, bcast(b, 6), b_sign, acc_lower,                   false,    sub_mul, false);
    acc_lower = ::mac_elem_32_conf(shft_8ch(a, 11),           a_sign, bcast(b, 7), b_sign, acc_lower,                   false,    sub_mul, false);

    return acc_upper.template grow<64>().insert(1, acc_lower);
}

template <typename T1, typename T2>
    requires(aie::detail::utils::is_one_of_v<T1, int8, uint8> && aie::detail::utils::is_one_of_v<T2, int8, uint8>)
__aie_inline
aie::accum<acc32, 64> msc_conv_8x8_8ch_conf(aie::vector<T1, 128> a, bool a_sign,
                                            aie::vector<T2, 64>  b, bool b_sign,
                                            aie::accum<acc32, 64> acc, bool zero_acc,
                                            bool shift16, bool sub_mul, bool sub_acc1)
{
    return mac_conv_8x8_8ch_conf(a, a_sign, b, b_sign, acc, zero_acc, false, !sub_mul, false);
}

template <typename T1, typename T2>
    requires(aie::detail::utils::is_one_of_v<T1, int8, uint8> && aie::detail::utils::is_one_of_v<T2, int8, uint8>)
__aie_inline
aie::accum<acc32, 64> mul_conv_8x8_8ch_conf(aie::vector<T1, 128> a, bool a_sign,
                                            aie::vector<T2, 64>  b, bool b_sign,
                                            bool sub_mul)
{
    return mac_conv_8x8_8ch_conf(a, a_sign, b, b_sign, aie::accum<acc32, 64>{}, true, false, sub_mul, false);
}

template <typename T1, typename T2>
    requires(aie::detail::utils::is_one_of_v<T1, int8, uint8> && aie::detail::utils::is_one_of_v<T2, int8, uint8>)
__aie_inline
aie::accum<acc32, 64> negmul_conv_8x8_8ch_conf(aie::vector<T1, 128> a, bool a_sign,
                                               aie::vector<T2, 64>  b, bool b_sign,
                                               bool sub_mul)
{
    return mac_conv_8x8_8ch_conf(a, a_sign, b, b_sign, aie::accum<acc32, 64>{}, true, false, !sub_mul, false);
}

template <typename T1, typename T2>
    requires(aie::detail::utils::is_one_of_v<T1, int8, uint8> && aie::detail::utils::is_one_of_v<T2, int8, uint8>)
__aie_inline
aie::accum<acc32, 64> mac_conv_8x8_8ch(aie::vector<T1, 128> a,
                                       aie::vector<T2, 64>  b,
                                       aie::accum<acc32, 64> acc)
{
    return mac_conv_8x8_8ch_conf(a, aie::detail::is_signed_v<T1>, b, aie::detail::is_signed_v<T2>, acc, false, false, false, false);
}

template <typename T1, typename T2>
    requires(aie::detail::utils::is_one_of_v<T1, int8, uint8> && aie::detail::utils::is_one_of_v<T2, int8, uint8>)
__aie_inline
aie::accum<acc32, 64> msc_conv_8x8_8ch(aie::vector<T1, 128> a,
                                       aie::vector<T2, 64>  b,
                                       aie::accum<acc32, 64> acc)
{
    return msc_conv_8x8_8ch_conf(a, aie::detail::is_signed_v<T1>, b, aie::detail::is_signed_v<T2>, acc, false, false, false, false);
}

template <typename T1, typename T2>
    requires(aie::detail::utils::is_one_of_v<T1, int8, uint8> && aie::detail::utils::is_one_of_v<T2, int8, uint8>)
__aie_inline
aie::accum<acc32, 64> mul_conv_8x8_8ch(aie::vector<T1, 128> a,
                                       aie::vector<T2, 64>  b)
{
    return mul_conv_8x8_8ch_conf(a, aie::detail::is_signed_v<T1>, b, aie::detail::is_signed_v<T2>, false);
}

template <typename T1, typename T2>
    requires(aie::detail::utils::is_one_of_v<T1, int8, uint8> && aie::detail::utils::is_one_of_v<T2, int8, uint8>)
__aie_inline
aie::accum<acc32, 64> negmul_conv_8x8_8ch(aie::vector<T1, 128> a,
                                          aie::vector<T2, 64>  b)
{
    return negmul_conv_8x8_8ch_conf(a, aie::detail::is_signed_v<T1>, b, aie::detail::is_signed_v<T2>, false);
}

} //namespace aie::emulated

#endif
