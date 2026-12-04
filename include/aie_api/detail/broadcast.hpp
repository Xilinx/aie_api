// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_BROADCAST__HPP__
#define __AIE_API_DETAIL_BROADCAST__HPP__

#include <algorithm>
#include <array>

#include "ld_st.hpp"
#include "utils.hpp"

#include "../concepts.hpp"
#include "../accum.hpp"
#include "../vector.hpp"

namespace aie::detail {

template <unsigned TypeBits, typename T, unsigned Elems>
struct broadcast_bits_impl
{
#if __AIE_API_PROVIDE_DEFAULT_SCALAR_IMPLEMENTATION__
    using vector_type = vector<T, Elems>;

    static vector_type run(T a)
    {
        vector_type ret;

        for (unsigned i = 0; i < Elems; ++i)
            ret[i] = a;

        return ret;
    }
#endif
};

template <unsigned TypeBits, typename T, unsigned Elems>
struct zeros_bits_impl
{
#if __AIE_API_PROVIDE_DEFAULT_SCALAR_IMPLEMENTATION__
    using vector_type = vector<T, Elems>;

    static vector_type run()
    {
        vector_type ret;

        for (unsigned i = 0; i < Elems; ++i) {
            if constexpr (vector_type::is_complex())
                ret[i] = T({0, 0});
            else
                ret[i] = T(0);
        }

        return ret;
    }
#endif
};

template <unsigned TypeBits, typename T, unsigned Elems>
struct broadcast_bits
{
    using vector_type = vector<T, Elems>;

    static vector_type run(const T &a)
    {
        return broadcast_bits_impl<TypeBits, T, Elems>::run(a);
    }

    template <unsigned Elems2>
    static vector_type run(vector_elem_const_ref<T, Elems2> a)
    {
#if __AIE_ARCH__ == 10
        return broadcast_bits_impl<TypeBits, T, Elems>::run(a);
#else
        return run(a.get());
#endif
    }

#if __AIE_ARCH__ >= 20
    template <unsigned Elems2>
    static vector_type run(const T (&arr)[Elems2])
    {
        return broadcast_bits_impl<TypeBits, T, Elems>::run(arr);
    }
#endif
};

template <typename T, unsigned Elems>
using broadcast = broadcast_bits<type_bits_v<T>, T, Elems>;

template <unsigned TypeBits, typename T, unsigned Elems, unsigned N>
struct broadcast_vector_bits_impl;

template <unsigned TypeBits, typename T, unsigned Elems, unsigned N>
struct broadcast_vector_bits
{
    using vector_type = vector<T, Elems>;

#if __AIE_ARCH__ >= 20

    template <unsigned Elems2> requires (Elems2 <= Elems)
    static vector_type run(const vector<T, Elems2> &v, unsigned index)
    {
        return broadcast_vector_bits_impl<TypeBits, T, Elems, N>::run(v, index);
    }

#endif
};

template <typename T, unsigned Elems, unsigned N>
using broadcast_vector = broadcast_vector_bits<type_bits_v<T>, T, Elems, N>;

template <unsigned TypeBits, typename T, unsigned Elems>
struct zeros_bits
{
    using vector_type = vector<T, Elems>;

    __aie_inline
    static vector_type run()
    {
#if __AIE_ARCH__ == 10
        if constexpr (vector_type::bits() == 128) {
            const vector<int32, 4> tmp(*(v4int32 *)ZERO);
            return vector_cast<T>(tmp);
        }
        else if constexpr (vector_type::bits() == 256) {
            const vector<int32, 8> tmp(*(v8int32 *)ZERO);
            return vector_cast<T>(tmp);
        }
        else if constexpr (vector_type::bits() == 512) {
            const vector<int32, 8> tmp(*(v8int32 *)ZERO);
            return vector_cast<T>(concat_vector(tmp, tmp));
        }
        else if constexpr (vector_type::bits() == 1024) {
            const vector<int32, 8> tmp(*(v8int32 *)ZERO);
            return vector_cast<T>(concat_vector(tmp, tmp, tmp, tmp));
        }
#else
        if constexpr (vector_type::is_complex())
            return zeros_bits_impl<TypeBits, T, Elems>::run();
        else
            return zeros_bits_impl<TypeBits, T, Elems>::run();
#endif
    }
};

template <typename T, unsigned Elems>
using zeros = zeros_bits<type_bits_v<T>, T, Elems>;

template <unsigned TypeBits, typename T, unsigned Elems>
struct ones_bits
{
    using vector_type = vector<T, Elems>;

    __aie_inline
    static vector_type run()
    {
        if constexpr (vector_type::is_complex())
            return broadcast_bits<TypeBits, T, Elems>::run(T{1, 0});
        else
            return broadcast_bits<TypeBits, T, Elems>::run(T(1));
    }
};

template <typename T, unsigned Elems>
using ones = ones_bits<type_bits_v<T>, T, Elems>;

template <unsigned TypeBits, typename T, unsigned Elems>
struct iota_bits
{
    using vector_type = vector<T, Elems>;

    // Index arithmetic is performed in a well-defined scalar type (float for
    // floating-point element types, a matching-signedness integer otherwise) to
    // avoid the ambiguous built-in operator overloads that the narrow element
    // types (int4/uint4/bfloat16/float16) expose. The final cast back to T
    // preserves the element type's wrap/precision behavior.
    using acc_type = std::conditional_t<is_floating_point_v<T>,
                                        float,
                                        std::conditional_t<is_signed_v<T>, int, unsigned>>;

    template <unsigned... Idx>
    __aie_inline
    static vector_type run_impl(T start, T step, std::integer_sequence<unsigned, Idx...>)
    {
        return vector_type(T(acc_type(start) + acc_type(Idx) * acc_type(step))...);
    }

    __aie_inline
    static vector_type run(T start, T step)
    {
        return run_impl(start, step, std::make_integer_sequence<unsigned, Elems>{});
    }
};

template <typename T, unsigned Elems>
using iota = iota_bits<type_bits_v<T>, T, Elems>;

// Element types whose conversion from an integer is implemented with
// intrinsics, such as float16, cannot be constructed during constant
// evaluation.
template <typename T>
static constexpr bool is_constant_constructible_v = requires { typename std::integral_constant<bool, (T(0u), true)>::type; };

// Index ramp [0, 1, ..., Elems - 1], held in read-only memory so that it can be
// obtained with a single vector load. Building the ramp by assigning each lane
// instead makes the compiler emit one insert per element, which is considerably
// more expensive.
template <typename T, unsigned Elems, bool ConstantRamp = is_constant_constructible_v<T>>
struct iota_ramp
{
    using vector_type = vector<T, Elems>;

    template <unsigned... Is>
    static constexpr std::array<T, Elems> init(std::integer_sequence<unsigned, Is...>)
    {
        std::array<T, Elems> r{T(Is)...};
        return r;
    }

    alignas(vector_decl_align) static constexpr std::array<T, Elems> values = init(std::make_integer_sequence<unsigned, Elems>());

    __aie_inline
    static vector_type run()
    {
        return load_vector<Elems>(values.data());
    }
};

// Element types that cannot be constructed at compile time need the ramp to be
// written lane by lane.
template <typename T, unsigned Elems>
struct iota_ramp<T, Elems, false>
{
    using vector_type = vector<T, Elems>;

    template <unsigned... Is>
    __aie_inline
    static vector_type run_impl(std::integer_sequence<unsigned, Is...>)
    {
        return vector_type(T(Is)...);
    }

    __aie_inline
    static vector_type run()
    {
        return run_impl(std::make_integer_sequence<unsigned, Elems>{});
    }
};

template <AccumClass Class>
struct zeros_type_for_accum;

template <AccumClass Class>
using zeros_type_for_accum_t = typename zeros_type_for_accum<Class>::type;

template <> struct zeros_type_for_accum<AccumClass::Int>  { using type = int32;    };
template <> struct zeros_type_for_accum<AccumClass::CInt> { using type = cint32;   };
#if __AIE_ARCH__ == 10
template <> struct zeros_type_for_accum<AccumClass::FP>   { using type = float;    };
#elif __AIE_ARCH__ == 20
template <> struct zeros_type_for_accum<AccumClass::FP>   { using type = float;    };
#elif __AIE_ARCH__ == 21 || __AIE_ARCH__ == 22
template <> struct zeros_type_for_accum<AccumClass::FP>   { using type = bfloat16; };
#endif
#if __AIE_ARCH__ == 10 || __AIE_API_COMPLEX_FP32_EMULATION__
template <> struct zeros_type_for_accum<AccumClass::CFP>  { using type = cfloat;   };
#endif

template <AccumClass Class, unsigned AccumBits, unsigned Elems>
struct zeros_acc_bits_impl;

template <AccumClass Class, unsigned AccumBits, unsigned Elems>
struct zeros_acc_bits
{
    using accum_tag  = accum_tag_t<Class, AccumBits>;
    using accum_type = accum<accum_tag, Elems>;

    __aie_inline
    static accum_type run()
    {
#if __AIE_ARCH__ == 10
        using zeros_type = zeros_type_for_accum_t<Class>;
        accum_type ret;

        constexpr unsigned num_accums = std::max(1u, (unsigned)(type_bits_v<zeros_type> * Elems) / 1024);

        accum<accum_tag, Elems / num_accums> tmp;
        tmp.from_vector(zeros<zeros_type, Elems / num_accums>::run());
        utils::unroll_for<unsigned, 0, num_accums>([&](auto idx) __aie_inline {
            ret.template insert<Elems / num_accums>(idx, tmp);
        });

        return ret;
#else
        return zeros_acc_bits_impl<Class, AccumBits, Elems>::run();
#endif
    }
};

template <AccumClass Class, unsigned AccumBits, unsigned Elems>
using zeros_acc = zeros_acc_bits<Class, AccumBits, Elems>;


}

#if __AIE_ARCH__ == 10

#include "aie1/broadcast.hpp"

#elif __AIE_ARCH__ == 20 || __AIE_ARCH__ == 21 || __AIE_ARCH__ == 22 || __AIE_ARCH__ == 40 || __AIE_ARCH__ == 41 || __AIE_ARCH__ == 42

#include "aie2/broadcast.hpp"

#endif

#endif
