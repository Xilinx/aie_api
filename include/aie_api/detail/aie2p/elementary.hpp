// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE2P_ELEMENTARY__HPP__
#define __AIE_API_DETAIL_AIE2P_ELEMENTARY__HPP__

#include <algorithm>

#include "../add.hpp"
#include "../broadcast.hpp"
#include "../filter.hpp"
#include "../neg.hpp"

#include "../aie2/tile.hpp"

namespace aie::detail {

template <unsigned Bits, typename TR, typename T, unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Fix2Float, Bits, TR, T, N>
{
    using vector_ret_type = vector<TR, N>;
    using     vector_type = vector<T, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign = vector_type::is_signed())
    {
        constexpr unsigned N_Op = std::max(N, 32u);

        using acc_fp_t  = aie::accum<accfloat, N_Op>;
        using acc_int_t = aie::accum<acc32,    N_Op>;

        const acc_fp_t magic_h(broadcast<int16, N_Op>::run(0x5301 - 128 * shift).template cast_to<bfloat16>());
        const acc_fp_t magic_l(broadcast<int16, N_Op>::run(0x4b01 - 128 * shift).template cast_to<bfloat16>());

        acc_fp_t vfp;
        if constexpr (sizeof(T) > 2) {
            acc_fp_t tmp;
            acc_int_t vint_h, vint_l;
            vint_h.from_vector_sign(filter<uint16, N_Op * 2, FilterOp::Odd >::run(v.template cast_to<uint16>().template grow<N_Op * 2>(), 1), sign);
            vint_l.from_vector_sign(filter<uint16, N_Op * 2, FilterOp::Even>::run(v.template cast_to<uint16>().template grow<N_Op * 2>(), 1), false);

            vint_h = add_accum<acc32, N_Op>::run(vint_h, false, magic_h.template cast_to<acc32>());
            vint_l = add_accum<acc32, N_Op>::run(vint_l, false, magic_l.template cast_to<acc32>());

            tmp = sub_accum<accfloat, N_Op>::run(vint_h.template cast_to<accfloat>(), false, magic_h);
            vfp = sub_accum<accfloat, N_Op>::run(vint_l.template cast_to<accfloat>(), false, magic_l);

            vfp = add_accum<accfloat, N_Op>::run(vfp, false, tmp);
        }
        else {
            accum<acc32, N> tmp;
                            tmp.from_vector_sign(v, sign);
            acc_int_t vint = tmp.template grow<N_Op>();

            vint = add_accum<acc32,    N_Op>::run(vint, false, magic_l.template cast_to<acc32>());
            vfp  = sub_accum<accfloat, N_Op>::run(vint.template cast_to<accfloat>(), false, magic_l);
        }

        return vfp.template extract<N>(0).template to_vector_sign<TR>(sign);
    }
};

#if __AIE_ARCH__ == 40 || __AIE_ARCH__ == 42

template <unsigned Bits, typename TR, typename T, unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Float2Fix, Bits, TR, T, N>
{
    using vector_ret_type = vector<TR, N>;
    using     vector_type = vector<T, N>;

    template <unsigned N_Op>
    static constexpr auto get_op()
    {
        if constexpr (type_bits_v<T> == 16) {
            if      constexpr (std::is_same_v<TR, int4>)   return [](auto v, auto shift, auto sign) __aie_inline { return ::to_v64int4(v, shift, sign); };
            else if constexpr (std::is_same_v<TR, uint4>)  return [](auto v, auto shift, auto sign) __aie_inline { return ::to_v64uint4(v, shift); };
            else if constexpr (std::is_same_v<TR, int8>)   return [](auto v, auto shift, auto sign) __aie_inline { return ::to_v64int8(v, shift, sign); };
            else if constexpr (std::is_same_v<TR, uint8>)  return [](auto v, auto shift, auto sign) __aie_inline { return ::to_v64uint8(v, shift); };
            else if constexpr (std::is_same_v<TR, int16>)  return [](auto v, auto shift, auto sign) __aie_inline { return ::to_v64int16(v, shift, sign); };
            else if constexpr (std::is_same_v<TR, uint16>) return [](auto v, auto shift, auto sign) __aie_inline { return ::to_v64uint16(v, shift); };

            if constexpr (N_Op == 16) {
                if      constexpr (std::is_same_v<TR, int32>)  return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v16int32(::extract_v16accfloat(::to_v32accfloat(v.template grow<32>()), 0), shift, sign); };
                else if constexpr (std::is_same_v<TR, uint32>) return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v16uint32(::extract_v16accfloat(::to_v32accfloat(v.template grow<32>()), 0), shift); };
            }
            else if constexpr (N_Op == 32) {
                if      constexpr (std::is_same_v<TR, int32>)  return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32int32(::to_v32accfloat(v), shift, sign); };
                else if constexpr (std::is_same_v<TR, uint32>) return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32uint32(::to_v32accfloat(v), shift); };
            }
        }
        else if constexpr (type_bits_v<T> == 32) {
            if constexpr (N_Op == 16) {
                if      constexpr (std::is_same_v<TR, int16>)  return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v16int16((v16accfloat)v, shift, sign); };
                else if constexpr (std::is_same_v<TR, uint16>) return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v16uint16((v16accfloat)v, shift); };

                if      constexpr (std::is_same_v<TR, int32>)  return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v16int32((v16accfloat)v, shift, sign); };
                else if constexpr (std::is_same_v<TR, uint32>) return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v16uint32((v16accfloat)v, shift); };
            }
            else if constexpr (N_Op == 32) {
                if      constexpr (std::is_same_v<TR, int4>)   return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32int4((v32accfloat)v, shift, sign); };
                else if constexpr (std::is_same_v<TR, uint4>)  return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32uint4((v32accfloat)v, shift); };
                else if constexpr (std::is_same_v<TR, int8>)   return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32int8((v32accfloat)v, shift, sign); };
                else if constexpr (std::is_same_v<TR, uint8>)  return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32uint8((v32accfloat)v, shift); };
                else if constexpr (std::is_same_v<TR, int16>)  return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32int16((v32accfloat)v, shift, sign); };
                else if constexpr (std::is_same_v<TR, uint16>) return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32uint16((v32accfloat)v, shift); };

                if      constexpr (std::is_same_v<TR, int32>)  return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32int32((v32accfloat)v, shift, sign); };
                else if constexpr (std::is_same_v<TR, uint32>) return [](auto &&v, auto shift, auto sign) __aie_inline { return ::to_v32uint32((v32accfloat)v, shift); };
            }
        }
    }

    static constexpr unsigned get_native_lanes()
    {
        if (type_bits_v<T> == 16) {
            if (type_bits_v<TR> < 32)
                return 64;
        }

        if (type_bits_v<TR> < 16)
            return 32;

        return std::clamp(N, 16u, 32u);
    }

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool v_sign = false)
    {
        constexpr unsigned native_lanes = get_native_lanes();

        constexpr auto op = get_op<native_lanes>();

        constexpr unsigned num_op = N < native_lanes? 1 : N / native_lanes;

        vector_ret_type ret;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            const vector<TR, native_lanes> tmp = op(v.template grow_extract<native_lanes>(idx), shift, v_sign);

            if constexpr (N < native_lanes)
                ret = tmp.template extract<N>(0);
            else
                ret.insert(idx, tmp);
        });

        return ret;
    }
};

template <AnyOf<int16, int32> TR, AnyOf<float16, bfloat16> T, unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Float2FixFloor, 16, TR, T, N>
{
    using vector_ret_type = vector<TR, N>;
    using     vector_type = vector<T, N>;

    static constexpr unsigned get_native_lanes()
    {
        // VCONV only takes X reigsters as input for float16->int16 (bfloat16->int16 since r0p51)
        // other type combinations require Y registers as input and destination registers
        constexpr unsigned min_native_bits = std::is_same_v<TR, int16>
#if !__AIE_API_512BIT_BF16_TO_INT16__
                                          && std::is_same_v<T, float16>
#endif
                                           ? 512
                                           : 1024;
        return std::clamp(N * 16, min_native_bits, 1024u) / type_bits_v<TR>;
    }

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
        constexpr unsigned native_elems = get_native_lanes();
        constexpr unsigned num_op = std::max(1u, N / native_elems);

        vector_ret_type ret;

        const auto saturation = get_sat();
        auto op = [&saturation]() __aie_inline {
            if constexpr (std::is_same_v<TR, int16> && native_elems == 64)
                return [&saturation](auto... args) __aie_inline {
                    return ::to_v64int16_conf(args..., rnd_floor, saturation);
                };
            else if constexpr (std::is_same_v<TR, int16> && native_elems == 32)
                return [&saturation](auto... args) __aie_inline {
                    return ::to_v32int16_conf(args..., rnd_floor, saturation);
                };
            else if constexpr (std::is_same_v<TR, int32>)
                return [&saturation](auto v, auto... args) __aie_inline {
                    return ::to_v32int32_conf(accum<accfloat, native_elems>(v), args..., rnd_floor, saturation);
                };
        }();

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            vector<TR, native_elems> tmp = op(v.template grow_extract<native_elems>(idx), shift);

            if constexpr (N <= native_elems)
                ret = tmp.template extract<N>(0);
            else
                ret.insert(idx, tmp);
        });

        return ret;
    }
};

#else

template <unsigned Bits, typename TR, typename T, unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Float2Fix, Bits, TR, T, N>
{
    using vector_ret_type = vector<TR, N>;
    using     vector_type = vector<T, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool v_sign = false)
    {
        constexpr unsigned N_Op = std::max(N, 32u);

        using upper_t = std::conditional_t<std::is_signed_v<TR>, int16, uint16>;

        using acc_fp_t  = aie::accum<accfloat, N_Op>;
        using acc_int_t = aie::accum<acc32, N_Op>;

        const acc_fp_t magic_h(broadcast<int16, N_Op>::run( 0x5301 - 128 * shift ).template cast_to<bfloat16>( ));
        const acc_fp_t magic_l(broadcast<int16, N_Op>::run( 0x4b01 - 128 * shift ).template cast_to<bfloat16>( ));

        const saturation_mode sat = tile::current().get_saturation();
        tile::current().set_saturation(saturation_mode::saturate);

        const acc_fp_t acc_input(v.template grow<N_Op>());
        acc_fp_t vfp = acc_input;
        acc_int_t vint;
        vector<upper_t, N_Op> out_h;
        vector<TR, N> output;

        if constexpr (sizeof(TR) > 2 ) {
            acc_fp_t tmp;
            vfp  = add_accum<accfloat, N_Op>::run(vfp, false, magic_h);
            vint = sub_accum<acc32,    N_Op>::run(vfp.template cast_to<acc32>(),
                                                  false,
                                                  magic_h.template cast_to<acc32>());

            out_h = vint.template to_vector<upper_t>();

            vint = add_accum<acc32, N_Op>::run(acc_int_t(out_h),
                                               false,
                                               magic_h.template cast_to<acc32>());
            tmp  = sub_accum<accfloat, N_Op>::run(vint.template cast_to<accfloat>(), false, magic_h);
            vfp  = sub_accum<accfloat, N_Op>::run(acc_input, false, tmp);
        }

        vfp  = add_accum<accfloat, N_Op>::run(vfp, false, magic_l);
        vint = sub_accum<acc32,    N_Op>::run(vfp.template cast_to<acc32>(),
                                              false,
                                              magic_l.template cast_to<acc32>());

        if constexpr (sizeof(TR) > 2) {
            auto out_lp = vint.template to_vector<uint16>();
            aie::accum<acc32, N_Op> vint_neg = neg_acc<32, acc32, N_Op>::run(vint.template grow_extract<N_Op>(0));
            auto out_ln = vint_neg.template to_vector<uint16>();

            using acc_t = aie::accum<acc64, N_Op>;
            acc_t tmp;
            tmp = add_accum<acc64, N_Op>::run(acc_t(out_h, 16), false, acc_t(out_lp));
            auto acc = sub_accum<acc64, N_Op>::run(tmp, false, acc_t(out_ln));
            output = acc.template to_vector_sign<TR>(v_sign).template extract<N>(0);
        }
        else {
            output = vint.template to_vector_sign<TR>(v_sign).template extract<N>(0);
        }

        tile::current().set_saturation(sat);

        return output;
    }
};

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Float2FixFloor, 16, int16, bfloat16, N>
{
    using vector_ret_type = vector<int16, N>;
    using     vector_type = vector<bfloat16, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
        constexpr unsigned num_op = N < 32? 1 : N / 32;

        vector_ret_type ret;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            vector<int32, 16> tmp1, tmp2;

            tmp1 = ::bfloat16_to_int(v.template grow_extract<16>(idx * 2), shift);

            if constexpr (N > 16)
                tmp2 = ::bfloat16_to_int(v.template grow_extract<16>(idx * 2 + 1), shift);

            tmp1 = ::shuffle(tmp1, tmp2, DINTLV_lo_16o32);

            if constexpr (N <= 16)
                ret = tmp1.cast_to<int16>().extract<N>(0);
            else
                ret.insert(idx, tmp1.cast_to<int16>());
        });

        return ret;
    }
};

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Float2FixFloor, 16, int32, bfloat16, N>
{
    using vector_ret_type = vector<int32, N>;
    using     vector_type = vector<bfloat16, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
        constexpr unsigned num_op = N < 16? 1 : N / 16;

        vector_ret_type ret;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            vector<int32, 16> tmp;

            tmp = ::bfloat16_to_int(v.template grow_extract<16>(idx), shift);

            if constexpr (N < 16)
                ret = tmp.extract<N>(0);
            else
                ret.insert(idx, tmp);
        });

        return ret;
    }
};

#if __AIE_API_FP16_TO_INT_SUPPORT__
template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Float2FixFloor, 16, int16, float16, N>
{
    using vector_ret_type = vector<int16, N>;
    using     vector_type = vector<float16, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
        constexpr unsigned num_op = N < 32? 1 : N / 32;

        vector_ret_type ret;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            vector<int32, 16> tmp1, tmp2;

#if defined(AIE_FP32_EMULATION_ACCURACY_FAST) || defined(AIE_FP32_EMULATION_ACCURACY_LOW)
            tmp1 = ::float16_to_int(v.template grow_extract<16>(idx * 2), shift);

            if constexpr (N > 16)
                tmp2 = ::float16_to_int(v.template grow_extract<16>(idx * 2 + 1), shift);
#else
            {
                v16accfloat af = ::to_v16accfloat(v.template grow_extract<16>(idx * 2));
                v16accfloat back_af = ::undef_v16accfloat();

                utils::unroll_times<16>([&](auto i) __aie_inline {
                    float f = me_primitive::ext_elem(af, i, 0);
                    int r = ::float2fix(f, shift);
                    float f_back = ::fix2float(r, shift);
                    tmp1[i] = r;
                    back_af = me_primitive::upd_elem(back_af, i, f_back);
                });

                v16accfloat diff = ::sub(af, back_af);
                unsigned int rounded_up = ::ltz((v16int32)diff);
                tmp1 = ::sub(tmp1, ::sel(::broadcast_to_v16int32(0),
                                         ::broadcast_to_v16int32(1), rounded_up));

                if constexpr (N > 16) {
                    v16accfloat af2 = ::to_v16accfloat(v.template grow_extract<16>(idx * 2 + 1));
                    v16accfloat back_af2 = ::undef_v16accfloat();

                    utils::unroll_times<16>([&](auto i) __aie_inline {
                        float f = me_primitive::ext_elem(af2, i, 0);
                        int r = ::float2fix(f, shift);
                        float f_back = ::fix2float(r, shift);
                        tmp2[i] = r;
                        back_af2 = me_primitive::upd_elem(back_af2, i, f_back);
                    });

                    v16accfloat diff2 = ::sub(af2, back_af2);
                    unsigned int rounded_up2 = ::ltz((v16int32)diff2);
                    tmp2 = ::sub(tmp2, ::sel(::broadcast_to_v16int32(0),
                                             ::broadcast_to_v16int32(1), rounded_up2));
                }
            }
#endif

            tmp1 = ::shuffle(tmp1, tmp2, DINTLV_lo_16o32);

            if constexpr (N <= 16)
                ret = tmp1.cast_to<int16>().extract<N>(0);
            else
                ret.insert(idx, tmp1.cast_to<int16>());
        });

        return ret;
    }
};

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Float2FixFloor, 16, int32, float16, N>
{
    using vector_ret_type = vector<int32, N>;
    using     vector_type = vector<float16, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
        constexpr unsigned num_op = N < 16? 1 : N / 16;

        vector_ret_type ret;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            vector<int32, 16> tmp;

#if defined(AIE_FP32_EMULATION_ACCURACY_FAST) || defined(AIE_FP32_EMULATION_ACCURACY_LOW)
            tmp = ::float16_to_int(v.template grow_extract<16>(idx), shift);
#else
            {
                v16accfloat af = ::to_v16accfloat(v.template grow_extract<16>(idx));
                v16accfloat back_af = ::undef_v16accfloat();

                utils::unroll_times<16>([&](auto i) __aie_inline {
                    float f = me_primitive::ext_elem(af, i, 0);
                    int r = ::float2fix(f, shift);
                    float f_back = ::fix2float(r, shift);
                    tmp[i] = r;
                    back_af = me_primitive::upd_elem(back_af, i, f_back);
                });

                v16accfloat diff = ::sub(af, back_af);
                unsigned int rounded_up = ::ltz((v16int32)diff);
                tmp = ::sub(tmp, ::sel(::broadcast_to_v16int32(0),
                                       ::broadcast_to_v16int32(1), rounded_up));
            }
#endif

            if constexpr (N < 16)
                ret = tmp.extract<N>(0);
            else
                ret.insert(idx, tmp);
        });

        return ret;
    }
};
#endif // __AIE_API_FP16_TO_INT_SUPPORT__

#endif

template <ElementaryOp Op, typename T, unsigned N>
#if __AIE_ARCH__ == 22 || __AIE_ARCH__ == 40 ||  __AIE_ARCH__ == 41 ||  __AIE_ARCH__ == 42
    requires(utils::is_one_of_v<T, bfloat16, float16> && (Op == ElementaryOp::Inv || Op == ElementaryOp::InvSqrt))
#else
    requires(utils::is_one_of_v<T, bfloat16>          && (Op == ElementaryOp::Inv || Op == ElementaryOp::InvSqrt))
#endif
struct elementary_vector_scalar_common
{
    using vector_ret_type = vector<T, N>;
    using     vector_type = vector<T, N>;

    __aie_inline
    static float scalar_op(float in) {
        if constexpr (Op == ElementaryOp::Inv)
            return ::inv(in);
        else if constexpr (Op == ElementaryOp::InvSqrt)
            return ::invsqrt(in);
    }

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
        vector_ret_type ret;
        accum<accfloat, N> v_float(v);

        constexpr unsigned native_lanes = 16;
        constexpr unsigned iter_lanes = std::min(native_lanes, N);
        constexpr unsigned num_op = N / iter_lanes;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
#if !__AIE_API_CINT_SUPPORT__ || defined(__AIECC__) // use 64b scalar intrinsic types when complex types are not available
            // Use 64b insert/push
            const vector<int32, native_lanes> subv = v_float.template grow_extract<native_lanes>(idx).template to_vector<float>().template cast_to<int32>();

            vector<int32, native_lanes> outv;
            for (unsigned l = 0; l < iter_lanes / 2; ++l) {
                v2int32 tmp = ::extract_v2int32(subv, l);
                float a = scalar_op(__builtin_bit_cast(float, ::extract_elem(tmp, 0)));
                float b = scalar_op(__builtin_bit_cast(float, ::extract_elem(tmp, 1)));
                tmp = ::set_v2int32(0, __builtin_bit_cast(int, a)),
                tmp = ::insert(tmp, 1, __builtin_bit_cast(int, b));

                // Use shiftl_elem as it does not need an index parameter
                // Note: shift_elem not implemented for non-complex 64b scalar types
                outv = ::shift_bytes(outv, ::broadcast_v2s32(tmp), 8);
            }
#else
            // Use cint32 for input / output vectors so that the compiler can generate 64b insert/extract
            const vector<cint32, native_lanes / 2> subv = v_float.template grow_extract<native_lanes>(idx).template to_vector<float>().template cast_to<cint32>();
            vector<cint32, native_lanes / 2> outv;

            for (unsigned l = 0; l < iter_lanes / 2; ++l) {
                cfloat tmp = __builtin_bit_cast(cfloat, subv.get(l));

                // Use shiftl_elem as it does not need an index parameter
                outv = ::shiftl_elem(outv, __builtin_bit_cast(cint32, cfloat(scalar_op(tmp.real), scalar_op(tmp.imag))));
            }
#endif

            const accum<accfloat, 16> tmp_acc(outv.template cast_to<float>());

            if constexpr (N < native_lanes)
                ret.insert(idx, tmp_acc.template to_vector<T>().template extract<N>(native_lanes / N - 1));
            else
                ret.insert(idx, tmp_acc.template to_vector<T>());
        });

        return ret;
    }
};

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Inv, 16, bfloat16, bfloat16, N> :
    public elementary_vector_scalar_common<ElementaryOp::Inv, bfloat16, N>
{};

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::InvSqrt, 16, bfloat16, bfloat16, N> :
    public elementary_vector_scalar_common<ElementaryOp::InvSqrt, bfloat16, N>
{};

#if __AIE_ARCH__ == 22 || __AIE_ARCH__ == 40 ||  __AIE_ARCH__ == 41 ||  __AIE_ARCH__ == 42

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Inv, 16, float16, float16, N> :
    public elementary_vector_scalar_common<ElementaryOp::Inv, float16, N>
{};

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::InvSqrt, 16, float16, float16, N> :
    public elementary_vector_scalar_common<ElementaryOp::InvSqrt, float16, N>
{};

#endif

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Tanh, 32, bfloat16, float, N>
{
    using vector_ret_type = vector<bfloat16, N>;
    using     vector_type = vector<float, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
#if __AIE_ARCH__ == 40 || __AIE_ARCH__ == 41 || __AIE_ARCH__ == 42
        constexpr unsigned native_lanes = 32;
#else
        constexpr unsigned native_lanes = 16;
#endif
        constexpr unsigned num_op = N < native_lanes ? 1 : N / native_lanes;

        vector_ret_type ret;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            const accum<accfloat, native_lanes> acc(v.template grow_extract<native_lanes>(idx));
            const vector<bfloat16, native_lanes> tmp = ::tanh(acc);

            if constexpr (N < native_lanes)
                ret = tmp.extract<N>(0);
            else
                ret.insert(idx, tmp);
        });

        return ret;
    }
};

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Exp2, 32, bfloat16, float, N>
{
    using vector_ret_type = vector<bfloat16, N>;
    using     vector_type = vector<float, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
#if __AIE_ARCH__ == 40 || __AIE_ARCH__ == 41 || __AIE_ARCH__ == 42
        constexpr unsigned native_lanes = 32;
#else
        constexpr unsigned native_lanes = 16;
#endif
        constexpr unsigned num_op = N < native_lanes? 1 : N / native_lanes;

        vector_ret_type ret;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            const accum<accfloat, native_lanes> acc(v.template grow_extract<native_lanes>(idx));
            const vector<bfloat16, native_lanes> tmp = ::exp2(acc);

            if constexpr (N < native_lanes)
                ret = tmp.extract<N>(0);
            else
                ret.insert(idx, tmp);
        });

        return ret;
    }
};

#if (__AIE_ARCH__ == 22 && __AIE_API_FP32_EMULATION__) || __AIE_API_FP32_SUPPORT__

// AIE2PS supports a more accurate instruction for exp2

template <unsigned N>
struct elementary_vector_bits_impl<ElementaryOp::Exp2, 32, float, float, N>
{
    using vector_ret_type = vector<float, N>;
    using     vector_type = vector<float, N>;

    __aie_inline
    static vector_ret_type run(const vector_type &v, int shift = 0, bool sign_dummy = false)
    {
#if __AIE_ARCH__ == 40 || __AIE_ARCH__ == 41 || __AIE_ARCH__ == 42
        constexpr unsigned native_lanes = 32;
#else
        constexpr unsigned native_lanes = 16;
#endif
        constexpr unsigned num_op = N < native_lanes? 1 : N / native_lanes;

        vector_ret_type ret;

        utils::unroll_times<num_op>([&](auto idx) __aie_inline {
            const accum<accfloat, native_lanes> acc(v.template grow_extract<native_lanes>(idx));
            const vector<float, native_lanes> tmp = accum<accfloat, native_lanes>(::exp2_bf20(acc)).template to_vector<float>();

            if constexpr (N < native_lanes)
                ret = tmp.extract<N>(0);
            else
                ret.insert(idx, tmp);
        });

        return ret;
    }
};

#endif

template <unsigned Bits, typename TR, typename T, unsigned N>
struct elementary_acc_bits_impl<ElementaryOp::Fix2Float, Bits, TR, T, N>
{
    using vector_ret_type = vector<TR, N>;
    using      accum_type = accum<T, N>;

    static constexpr unsigned native_elems = native_vector_length_v<TR>;

    using           add = add<TR, native_elems>;
    template <typename U>
    using      to_float = elementary_vector_bits_impl<ElementaryOp::Fix2Float, 16, TR, U, native_elems>;
    using   signed_type = vector<int16,  native_elems>;
    using unsigned_type = vector<uint16, native_elems>;

    template <typename U>
    __aie_inline
    static auto srs_helper(auto acc, int shift)
    {
#if __AIE_ARCH__ == 21 || __AIE_ARCH__ == 22
        constexpr auto sat_mode = (unsigned)::aie::saturation_mode::none;
        constexpr auto rnd_mode = (unsigned)::aie::rounding_mode::floor;
        if constexpr (native_elems == 16) {
            if      constexpr (std::is_same_v<U, int16>)  return   signed_type(::srs_to_v16int16_conf (acc, shift, sat_mode, rnd_mode));
            else if constexpr (std::is_same_v<U, uint16>) return unsigned_type(::srs_to_v16uint16_conf(acc, shift, sat_mode, rnd_mode));
        }
        else {
            if      constexpr (std::is_same_v<U, int16>)  return   signed_type(::srs_to_v32int16_conf (acc, shift, sat_mode, rnd_mode));
            else if constexpr (std::is_same_v<U, uint16>) return unsigned_type(::srs_to_v32uint16_conf(acc, shift, sat_mode, rnd_mode));
        }
#elif __AIE_ARCH__ == 40 || __AIE_ARCH__ == 41 || __AIE_ARCH__ == 42
        //FIXME: Support dynamic sign CRVO-9601
        if      constexpr (std::is_same_v<U, int16>)  return   signed_type(::to_v32int16 (acc, shift));
        else if constexpr (std::is_same_v<U, uint16>) return unsigned_type(::to_v32uint16(acc, shift));
#endif
    }

    __aie_inline
    static vector_ret_type run(const accum_type &acc, int shift = 0)
    {
        vector_ret_type ret;

        utils::unroll_times<std::max(1u, N / native_elems)>([&](unsigned idx) {
            vector<TR, native_elems> v;

            if      constexpr (Bits == 32) {
                v =             to_float< int16>::run(srs_helper< int16>(acc.template grow_extract<native_elems>(idx), 16), shift-16);
                v = add::run(v, to_float<uint16>::run(srs_helper<uint16>(acc.template grow_extract<native_elems>(idx),  0), shift   ));
            }
            else if constexpr (Bits == 64) {
                v =             to_float< int16>::run(srs_helper< int16>(acc.template grow_extract<native_elems>(idx), 48), shift-48);
                v = add::run(v, to_float<uint16>::run(srs_helper<uint16>(acc.template grow_extract<native_elems>(idx), 32), shift-32));
                v = add::run(v, to_float<uint16>::run(srs_helper<uint16>(acc.template grow_extract<native_elems>(idx), 16), shift-16));
                v = add::run(v, to_float<uint16>::run(srs_helper<uint16>(acc.template grow_extract<native_elems>(idx),  0), shift   ));
            }

            ret.insert(idx, v.template extract<std::min(N, native_elems)>(0));
        });

        return ret;
    }
};

template <unsigned TypeBits, typename TR> requires(utils::is_one_of_v<TR, int16, int32>)
struct elementary_bits_impl<ElementaryOp::Float2Fix, TypeBits, TR, float>
{
    using  T = float;

    __aie_inline
    static TR run(const T &a, int shift = 0)
    {
        return ::float2fix(a, shift);
    }
};

template <unsigned TypeBits, typename T> requires(utils::is_one_of_v<T, int16, int32>)
struct elementary_bits_impl<ElementaryOp::Fix2Float, TypeBits, float, T>
{
    using  TR = float;

    __aie_inline
    static TR run(const T &a, int shift = 0)
    {
        return ::fix2float(a, shift);
    }
};

template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Inv, TypeBits, float, float>
{
    using  T = float;
    using TR = float;

    __aie_inline
    static TR run(const T &a, int shift = 0)
    {
        return ::inv(a);
    }
};

template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::InvSqrt, TypeBits, float, float>
{
    using  T = float;
    using TR = float;

    __aie_inline
    static TR run(const T &a, int shift = 0)
    {
        return ::invsqrt(a);
    }
};


template <ElementaryOp Op, unsigned TypeBits, typename TR, typename T>
struct elementary_bits_common_impl
{
    static constexpr unsigned native_elems = 512 / TypeBits;

    __aie_inline
    static TR run(const T &a, int shift = 0)
    {
        vector<T, native_elems> v(a);

        return elementary_vector<Op, TR, T, native_elems>::run(v, shift)[0];
    }
};

template <unsigned TypeBits, typename TR, typename T>
    requires(is_floating_point_v<TR> && is_floating_point_v<T>)
struct elementary_bits_common_impl<ElementaryOp::Sqrt, TypeBits, TR, T>
{
    __aie_inline
    static TR run(const T &a, int shift = 0)
    {
        return TR(::_sqrtf(a));
    }
};

template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Fix2Float, TypeBits, bfloat16, int16> : elementary_bits_common_impl<ElementaryOp::Fix2Float, TypeBits, bfloat16, int16> {};
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Fix2Float, TypeBits, bfloat16, int32> : elementary_bits_common_impl<ElementaryOp::Fix2Float, TypeBits, bfloat16, int32> {};

template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Inv,     TypeBits, bfloat16, bfloat16> : elementary_bits_common_impl<ElementaryOp::Inv,      TypeBits, bfloat16, bfloat16> {};
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::InvSqrt, TypeBits, bfloat16, bfloat16> : elementary_bits_common_impl<ElementaryOp::InvSqrt,  TypeBits, bfloat16, bfloat16> {};

template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Sqrt, TypeBits, float, float>       : elementary_bits_common_impl<ElementaryOp::Sqrt,  TypeBits, float, float> {};
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Sqrt, TypeBits, bfloat16, bfloat16> : elementary_bits_common_impl<ElementaryOp::Sqrt,  TypeBits, bfloat16, bfloat16> {};
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Sqrt, TypeBits, float, bfloat16>    : elementary_bits_common_impl<ElementaryOp::Sqrt,  TypeBits, float, bfloat16> {};

#if !AIE_API_NATIVE
#if __AIE_API_SCALAR_TANH_EXP2_SUPPORT__
// AIE2P, AIE2PS and AIE4 have scalar _tanh intrinsic in core model
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Tanh, TypeBits, bfloat16, float>
{
    __aie_inline
    static bfloat16 run(const float &a, int shift = 0)
    {
        return ::_tanh(a);
    }
};
#else
// Older core models lack the scalar intrinsic: fall back to the vector broadcast path
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Tanh, TypeBits, bfloat16, float>    : elementary_bits_common_impl<ElementaryOp::Tanh, TypeBits, bfloat16, float> {};
#endif

#if __AIE_ARCH__ == 21 && __AIE_API_SCALAR_TANH_EXP2_SUPPORT__
// AIE2P has scalar _exp2 intrinsic in core model (float -> bfloat16)
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Exp2, TypeBits, bfloat16, float>
{
    __aie_inline
    static bfloat16 run(const float &a, int shift = 0)
    {
        return ::_exp2(a);
    }
};
#else
// AIE2PS, AIE4, and older AIE2P models: use vector broadcast path for bfloat16 output
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Exp2, TypeBits, bfloat16, float>    : elementary_bits_common_impl<ElementaryOp::Exp2, TypeBits, bfloat16, float> {};
#endif

#if (__AIE_ARCH__ == 22 && __AIE_API_FP32_EMULATION__) || __AIE_API_FP32_SUPPORT__
#if __AIE_API_SCALAR_TANH_EXP2_SUPPORT__
// AIE2PS and AIE4 have scalar _exp2_bf20 intrinsic in core model
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Exp2, TypeBits, float, float>
{
    __aie_inline
    static float run(const float &a, int shift = 0)
    {
        return ::_exp2_bf20(a);
    }
};
#else
// Older core models lack the scalar intrinsic: fall back to the vector broadcast path
template <unsigned TypeBits>
struct elementary_bits_impl<ElementaryOp::Exp2, TypeBits, float, float>    : elementary_bits_common_impl<ElementaryOp::Exp2, TypeBits, float, float> {};
#endif
#endif
#endif // !AIE_API_NATIVE

}

#endif

