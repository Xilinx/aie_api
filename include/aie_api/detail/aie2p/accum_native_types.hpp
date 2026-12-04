// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE2P_ACCUM_NATIVE_TYPES__HPP__
#define __AIE_API_DETAIL_AIE2P_ACCUM_NATIVE_TYPES__HPP__

namespace aie::detail {

template <typename AccumTag>
struct accum_native_type;

template <> struct accum_native_type<acc16>    { using type = acc32; };
template <> struct accum_native_type<acc24>    { using type = acc32; };
template <> struct accum_native_type<acc32>    { using type = acc32; };

template <> struct accum_native_type<acc40>    { using type = acc64; };
template <> struct accum_native_type<acc48>    { using type = acc64; };
template <> struct accum_native_type<acc56>    { using type = acc64; };
template <> struct accum_native_type<acc64>    { using type = acc64; };

template <> struct accum_native_type<accfloat> { using type = accfloat; };

#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
template <> struct accum_native_type<cacc16>   { using type = cacc64; };
template <> struct accum_native_type<cacc24>   { using type = cacc64; };
template <> struct accum_native_type<cacc32>   { using type = cacc64; };

template <> struct accum_native_type<cacc40>   { using type = cacc64; };
template <> struct accum_native_type<cacc48>   { using type = cacc64; };
template <> struct accum_native_type<cacc56>   { using type = cacc64; };
template <> struct accum_native_type<cacc64>   { using type = cacc64; };
#endif

#if __AIE_API_COMPLEX_FP32_EMULATION__
template <> struct accum_native_type<caccfloat> { using type = caccfloat; };
#endif

template <typename AccumTag>
struct accum_class_for_tag;

template <> struct accum_class_for_tag<exact_acc32> { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_tag<exact_acc64> { static constexpr AccumClass value() { return AccumClass::Int;  } };

template <> struct accum_bits_for_tag<exact_acc32>  { static constexpr unsigned value() { return 32; } };
template <> struct accum_bits_for_tag<exact_acc64>  { static constexpr unsigned value() { return 64; } };

template <typename T>
struct accum_class_for_type;

template <> struct accum_class_for_type<int4>      { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<uint4>     { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<int8>      { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<uint8>     { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<int16>     { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<uint16>    { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<int32>     { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<uint32>    { static constexpr AccumClass value() { return AccumClass::Int;  } };
#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
template <> struct accum_class_for_type<cint16>    { static constexpr AccumClass value() { return AccumClass::CInt; } };
template <> struct accum_class_for_type<cint32>    { static constexpr AccumClass value() { return AccumClass::CInt; } };
#endif
template <> struct accum_class_for_type<bfloat16>  { static constexpr AccumClass value() { return AccumClass::FP;   } };
#if __AIE_API_FP8_SUPPORT__
template <> struct accum_class_for_type<float8 >   { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif
#if __AIE_API_SMALLFP_SUPPORT__
template <> struct accum_class_for_type<float4 >   { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<float6 >   { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif
#if __AIE_API_BF8_SUPPORT__
template <> struct accum_class_for_type<bfloat8>   { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif
#if __AIE_API_FP16_SUPPORT__
template <> struct accum_class_for_type<float16>   { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif
#if __AIE_API_FP32_EMULATION__ || __AIE_API_FP32_SUPPORT__
template <> struct accum_class_for_type<float>     { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif
#if __AIE_API_COMPLEX_FP32_EMULATION__
#if __AIE_API_CBF16_SUPPORT__
template <> struct accum_class_for_type<cbfloat16> { static constexpr AccumClass value() { return AccumClass::CFP; } };
#endif
template <> struct accum_class_for_type<cfloat>    { static constexpr AccumClass value() { return AccumClass::CFP; } };
#endif
#if __AIE_API_SMALLINT_SUPPORT__
template <> struct accum_class_for_type<int1>      { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<uint1>     { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<int2>      { static constexpr AccumClass value() { return AccumClass::Int;  } };
template <> struct accum_class_for_type<uint2>     { static constexpr AccumClass value() { return AccumClass::Int;  } };
#endif
#if __AIE_ARCH__ == 21
template <> struct accum_class_for_type<bfp16ebs8>  { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<bfp16ebs16> { static constexpr AccumClass value() { return AccumClass::FP;   } };
#elif __AIE_ARCH__ == 22
template <> struct accum_class_for_type<mx4>        { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<mx6>        { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<mx9>        { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif
#if __AIE_API_MX6_SUPPORT__
template <> struct accum_class_for_type<mx6>        { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<mx6b>       { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif
#if __AIE_API_MXINT_SUPPORT__
template <> struct accum_class_for_type<mxint8_ebs8>  { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<mxint8_ebs16> { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<mxint8_ebs32> { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif
#if __AIE_API_MXFP_SUPPORT__
template <> struct accum_class_for_type<mxfp4>        { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<mxfp6>        { static constexpr AccumClass value() { return AccumClass::FP;   } };
template <> struct accum_class_for_type<mxfp8>        { static constexpr AccumClass value() { return AccumClass::FP;   } };
#endif

template <typename T> struct native_accum_traits;

template <> struct native_accum_traits<     v8acc32> { using value_type =     acc32; static constexpr unsigned size =  8; };
template <> struct native_accum_traits<    v16acc32> { using value_type =     acc32; static constexpr unsigned size = 16; };
template <> struct native_accum_traits<    v32acc32> { using value_type =     acc32; static constexpr unsigned size = 32; };
template <> struct native_accum_traits<    v64acc32> { using value_type =     acc32; static constexpr unsigned size = 64; };

template <> struct native_accum_traits<     v4acc64> { using value_type =     acc64; static constexpr unsigned size =  4; };
template <> struct native_accum_traits<     v8acc64> { using value_type =     acc64; static constexpr unsigned size =  8; };
template <> struct native_accum_traits<    v16acc64> { using value_type =     acc64; static constexpr unsigned size = 16; };
template <> struct native_accum_traits<    v32acc64> { using value_type =     acc64; static constexpr unsigned size = 32; };

#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
template <> struct native_accum_traits<    v2cacc64> { using value_type =    cacc64; static constexpr unsigned size =  2; };
template <> struct native_accum_traits<    v4cacc64> { using value_type =    cacc64; static constexpr unsigned size =  4; };
template <> struct native_accum_traits<    v8cacc64> { using value_type =    cacc64; static constexpr unsigned size =  8; };
template <> struct native_accum_traits<   v16cacc64> { using value_type =    cacc64; static constexpr unsigned size = 16; };
#endif

template <> struct native_accum_traits<  v8accfloat> { using value_type =  accfloat; static constexpr unsigned size =  8; };
template <> struct native_accum_traits< v16accfloat> { using value_type =  accfloat; static constexpr unsigned size = 16; };
template <> struct native_accum_traits< v32accfloat> { using value_type =  accfloat; static constexpr unsigned size = 32; };
template <> struct native_accum_traits< v64accfloat> { using value_type =  accfloat; static constexpr unsigned size = 64; };

#if __AIE_API_COMPLEX_FP32_EMULATION__
template <> struct native_accum_traits<  v4caccfloat> { using value_type =  caccfloat; static constexpr unsigned size =  4; };
template <> struct native_accum_traits<  v8caccfloat> { using value_type =  caccfloat; static constexpr unsigned size =  8; };
template <> struct native_accum_traits< v16caccfloat> { using value_type =  caccfloat; static constexpr unsigned size = 16; };
template <> struct native_accum_traits< v32caccfloat> { using value_type =  caccfloat; static constexpr unsigned size = 32; };
#endif


template <AccumClass Class, unsigned Bits, unsigned Elems>
struct accum_storage;

template <AccumClass Class, unsigned Bits, unsigned Elems>
using accum_storage_t = typename accum_storage<Class, Bits, Elems>::type;

template <unsigned Elems, typename NativeStorage>
struct compound_accum_storage
{
    static_assert(utils::is_powerof2(Elems), "Accum sizes are required to be powers of two");

    static constexpr unsigned native_elems = native_accum_traits<typename NativeStorage::type>::size;
    static constexpr unsigned N = Elems / native_elems;
    using native_type = typename NativeStorage::type;

    using type = std::array<native_type, N>;
    static type undef() { return utils::make_array<N>(NativeStorage::undef); }
};

template <>                               struct accum_storage<AccumClass::Int,  32,   8> { using type =  v8acc32; static type undef() { return undef_v8acc32();  } };
template <>                               struct accum_storage<AccumClass::Int,  32,  16> { using type = v16acc32; static type undef() { return undef_v16acc32(); } };
template <>                               struct accum_storage<AccumClass::Int,  32,  32> { using type = v32acc32; static type undef() { return undef_v32acc32(); } };
template <>                               struct accum_storage<AccumClass::Int,  32,  64> { using type = v64acc32; static type undef() { return undef_v64acc32(); } };
template <unsigned N> requires (N >= 128) struct accum_storage<AccumClass::Int,  32,   N> : compound_accum_storage<N, accum_storage<AccumClass::Int, 32, 64>> {};

template <>                               struct accum_storage<AccumClass::Int,  64,   4> { using type =  v4acc64; static type undef() { return undef_v4acc64();  } };
template <>                               struct accum_storage<AccumClass::Int,  64,   8> { using type =  v8acc64; static type undef() { return undef_v8acc64();  } };
template <>                               struct accum_storage<AccumClass::Int,  64,  16> { using type = v16acc64; static type undef() { return undef_v16acc64(); } };
template <>                               struct accum_storage<AccumClass::Int,  64,  32> { using type = v32acc64; static type undef() { return undef_v32acc64(); } };
template <unsigned N> requires (N >=  64) struct accum_storage<AccumClass::Int,  64,   N> : compound_accum_storage<N, accum_storage<AccumClass::Int, 64, 32>> {};

#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
template <>                               struct accum_storage<AccumClass::CInt, 64,   2> { using type =  v2cacc64; static type undef() { return undef_v2cacc64();  } };
template <>                               struct accum_storage<AccumClass::CInt, 64,   4> { using type =  v4cacc64; static type undef() { return undef_v4cacc64();  } };
template <>                               struct accum_storage<AccumClass::CInt, 64,   8> { using type =  v8cacc64; static type undef() { return undef_v8cacc64();  } };
template <>                               struct accum_storage<AccumClass::CInt, 64,  16> { using type = v16cacc64; static type undef() { return undef_v16cacc64(); } };
template <unsigned N> requires (N >=  32) struct accum_storage<AccumClass::CInt, 64,   N> : compound_accum_storage<N, accum_storage<AccumClass::CInt, 64, 16>> {};
#endif

template <>                               struct accum_storage<AccumClass::FP,   32,   4> { using type =  v8accfloat; static type undef() { return undef_v8accfloat();  } };
template <>                               struct accum_storage<AccumClass::FP,   32,   8> { using type =  v8accfloat; static type undef() { return undef_v8accfloat();  } };
template <>                               struct accum_storage<AccumClass::FP,   32,  16> { using type = v16accfloat; static type undef() { return undef_v16accfloat(); } };
template <>                               struct accum_storage<AccumClass::FP,   32,  32> { using type = v32accfloat; static type undef() { return undef_v32accfloat(); } };
template <>                               struct accum_storage<AccumClass::FP,   32,  64> { using type = v64accfloat; static type undef() { return undef_v64accfloat(); } };
template <unsigned N> requires (N >= 128) struct accum_storage<AccumClass::FP,   32,   N> : compound_accum_storage<N, accum_storage<AccumClass::FP, 32, 64>> {};

#if __AIE_API_COMPLEX_FP32_EMULATION__
template <>                               struct accum_storage<AccumClass::CFP,  32,   2> { using type =  v4caccfloat; static type undef() { return undef_v4caccfloat();  } };
template <>                               struct accum_storage<AccumClass::CFP,  32,   4> { using type =  v4caccfloat; static type undef() { return undef_v4caccfloat();  } };
template <>                               struct accum_storage<AccumClass::CFP,  32,   8> { using type =  v8caccfloat; static type undef() { return undef_v8caccfloat();  } };
template <>                               struct accum_storage<AccumClass::CFP,  32,  16> { using type = v16caccfloat; static type undef() { return undef_v16caccfloat(); } };
template <>                               struct accum_storage<AccumClass::CFP,  32,  32> { using type = v32caccfloat; static type undef() { return undef_v32caccfloat(); } };
template <unsigned N> requires (N >=  64) struct accum_storage<AccumClass::CFP,  32,   N> : compound_accum_storage<N, accum_storage<AccumClass::CFP, 32, 32>> {};
#endif

} // namespace aie::detail

#endif // __AIE_API_DETAIL_AIE2P_ACCUM_NATIVE_TYPES__HPP__

