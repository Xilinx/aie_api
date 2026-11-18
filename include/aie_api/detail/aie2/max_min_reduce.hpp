// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE2_MAX_MIN_REDUCE__HPP__
#define __AIE_API_DETAIL_AIE2_MAX_MIN_REDUCE__HPP__

#include <algorithm>
#include <limits>

#include "../max_min.hpp"
#include "../shuffle.hpp"
#include "../vector.hpp"
#include "../utils.hpp"

namespace aie::detail {

template <typename T, unsigned Elems, MaxMinOperation Op>
struct max_min_bits_reduce_impl<4, T, Elems, Op>
{
    using vector_type = vector<T, Elems>;

    __aie_inline
    static T run(const vector_type &v)
    {
        using next_type = utils::get_next_integer_type_t<T>;

        return (T) max_min_bits_reduce_impl<8, next_type, Elems, Op>::run(v.unpack());
    }

    __aie_inline
    static T run(const T &partial, const vector_type &v)
    {
        using next_type = utils::get_next_integer_type_t<T>;

        return (T) max_min_bits_reduce_impl<8, next_type, Elems, Op>::run((next_type)partial, v.unpack());
    }
};

template <typename T, unsigned Elems, MaxMinOperation Op>
struct max_min_bits_reduce_impl<8, T, Elems, Op>
{
    static constexpr unsigned native_elems = native_vector_length_v<T>;
    static constexpr unsigned      num_ops = std::max(1u, Elems / native_elems);

    using vector_type = vector<T, Elems>;
    using native_impl = max_min_bits_reduce_impl<8, T, native_elems, Op>;

    static constexpr auto op = get_max_min_op<Op>();

    __aie_inline
    static T run(const vector_type &v)
    {
        constexpr auto op = get_max_min_op<Op>();

        if constexpr (Elems <= native_elems) {
            vector<T, native_elems> tmp = v.template grow<native_elems>();

            utils::unroll_times<utils::log2(Elems)>([&](auto idx) __aie_inline {
                tmp = op(tmp, ::shift_bytes(tmp, vector<T, native_elems>(), Elems >> (idx + 1)));
            });

            return (T) tmp[0];
        }
        else {
            using cmp_impl = max_min_bits_impl<8, T, native_elems, Op>;

            vector<T, native_elems> tmp = cmp_impl::run(v.template extract<native_elems>(0),
                                                        v.template extract<native_elems>(1));

            utils::unroll_times<num_ops - 2>([&](unsigned idx) __aie_inline {
                tmp = cmp_impl::run(tmp,
                                    v.template extract<native_elems>(2 + idx));
            });

            return native_impl::run(tmp);
        }
    }

    __aie_inline
    static T run(const T &partial, const vector_type &v)
    {
        if constexpr (Op == MaxMinOperation::Max)
            return std::max(partial, run(v));
        else
            return std::min(partial, run(v));
    }
};

template <typename T, unsigned Elems, MaxMinOperation Op>
struct max_min_bits_reduce_impl<16, T, Elems, Op>
{
    static constexpr unsigned native_elems = native_vector_length_v<T>;
    static constexpr unsigned      num_ops = std::max(1u, Elems / native_elems);

    using vector_type = vector<T, Elems>;
    using native_impl = max_min_bits_reduce_impl<16, T, native_elems, Op>;

    static constexpr auto op = get_max_min_op<Op>();

    __aie_inline
    static T run(const vector_type &v)
    {
        if constexpr (Elems <= native_elems) {
            vector<T, native_elems> tmp = v.template grow<native_elems>();

            utils::unroll_times<utils::log2(Elems)>([&](auto idx) __aie_inline {
                tmp = op(tmp, ::shift_bytes(tmp, vector<T, native_elems>(), (Elems >> (idx + 1)) * sizeof(T)));
            });

            return (T) tmp[0];
        }
        else {
            using cmp_impl = max_min_bits_impl<16, T, native_elems, Op>;

            vector<T, native_elems> tmp = cmp_impl::run(v.template extract<native_elems>(0),
                                                        v.template extract<native_elems>(1));

            utils::unroll_times<num_ops - 2>([&](unsigned idx) __aie_inline {
                tmp = cmp_impl::run(tmp,
                                    v.template extract<native_elems>(2 + idx));
            });

            return native_impl::run(tmp);
        }
    }

    __aie_inline
    static T run(const T &partial, const vector_type &v)
    {
        if constexpr (Op == MaxMinOperation::Max)
            return std::max(partial, run(v));
        else
            return std::min(partial, run(v));
    }
};

template <typename T, unsigned Elems, MaxMinOperation Op>
struct max_min_bits_reduce_impl<32, T, Elems, Op>
{
    static constexpr unsigned native_elems = native_vector_length_v<T>;
    static constexpr unsigned      num_ops = std::max(1u, Elems / native_elems);

    using vector_type = vector<T, Elems>;
    using native_impl = max_min_bits_reduce_impl<32, T, native_elems, Op>;

    static constexpr auto op = get_max_min_op<Op>();

    __aie_inline
    static T run(const vector_type &v)
    {
        if constexpr (Elems <= native_elems) {
            vector<T, native_elems> tmp = v.template grow<native_elems>();

            utils::unroll_times<utils::log2(Elems)>([&](auto idx) __aie_inline {
                tmp = op(tmp, ::shift_bytes(tmp, vector<T, native_elems>(), (Elems >> (idx + 1)) * sizeof(T)));
            });

            return (T) tmp[0];
        }
        else {
            using cmp_impl = max_min_bits_impl<32, T, native_elems, Op>;

            vector<T, native_elems> tmp = cmp_impl::run(v.template extract<native_elems>(0),
                                                        v.template extract<native_elems>(1));

            utils::unroll_times<num_ops - 2>([&](unsigned idx) __aie_inline {
                tmp = cmp_impl::run(tmp,
                                    v.template extract<native_elems>(2 + idx));
            });

            return native_impl::run(tmp);
        }
    }

    __aie_inline
    static T run(const T &partial, const vector_type &v)
    {
        if constexpr (Op == MaxMinOperation::Max)
            return std::max(partial, run(v));
        else
            return std::min(partial, run(v));
    }
};

#if __AIE_ARCH__ == 40 || __AIE_ARCH__ == 42
template <typename T, unsigned Elems, MaxMinOperation Op> requires (utils::is_one_of_v<T, int32, float>)
struct max_min_bits_reduce_impl<32, T, Elems, Op>
{
    using vector_type = vector<T, Elems>;

    static constexpr unsigned native_elems = 32;
    using native_op = max_min_bits_reduce_impl<32, T, native_elems, Op>;

    static constexpr auto scalar_op = [](auto &&... args) __aie_inline {
        if      constexpr (Op == MaxMinOperation::Max) return std::max(args...);
        else if constexpr (Op == MaxMinOperation::Min) return std::min(args...);
    };

    static constexpr auto reduce_op = [](auto &&... args) __aie_inline {
        if      constexpr (Op == MaxMinOperation::Max) return ::max_reduce(args...);
        else if constexpr (Op == MaxMinOperation::Min) return ::min_reduce(args...);
    };

    __aie_inline
    static T run(const vector_type &v)
    {
        if constexpr (Elems < native_elems) {
            constexpr T pad_value = (Op == MaxMinOperation::Max) ? std::numeric_limits<T>::min()
                                                                 : std::numeric_limits<T>::max();
            vector<T, native_elems> pad = broadcast<T, native_elems>::run(pad_value);
            vector<T, native_elems> tmp = select<T, native_elems>::run(pad,
                                                                       v.template grow<native_elems>(),
                                                                       mask<Elems>(true).template grow<native_elems>());

            return native_op::run(tmp);
        }
        else if constexpr (Elems == native_elems) {
            return reduce_op(v);
        }
        else {
            T partial = reduce_op(v.template extract<native_elems>(0));

            constexpr unsigned num_ops = Elems / native_elems;
            utils::unroll_for<unsigned, 1, num_ops>([&](unsigned idx) __aie_inline {
                partial = reduce_op(v.template extract<native_elems>(idx), partial);
            });

            return partial;
        }
    }

    __aie_inline
    static T run(T partial, const vector_type &v)
    {
        if constexpr (Elems < native_elems) {
            vector<T, native_elems> pad = broadcast<T, native_elems>::run(partial);
            vector<T, native_elems> tmp = select<T, native_elems>::run(pad,
                                                                       v.template grow<native_elems>(),
                                                                       mask<Elems>(true).template grow<native_elems>());

            return native_op::run(tmp);
        }
        else if constexpr (Elems == native_elems) {
            return reduce_op(v, partial);
        }
        else {
            constexpr unsigned num_ops = Elems / native_elems;
            utils::unroll_for<unsigned, 0, num_ops>([&](unsigned idx) __aie_inline {
                partial = reduce_op(v.template extract<native_elems>(idx),
                                    partial);
            });

            return partial;
        }
    }
};
#endif

}

#endif
