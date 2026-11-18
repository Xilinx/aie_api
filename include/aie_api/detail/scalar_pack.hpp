// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_SCALAR_PACK__HPP__
#define __AIE_API_DETAIL_SCALAR_PACK__HPP__

namespace aie::detail {

// Creates a scalar value from multiple narrower scalar values
// Example: create 32bit scalar from 4 int8 values or from 8 int4 values
template <typename T, unsigned N>
auto pack_to_scalar(const T (&a)[N]) {

    // Fast path: use bulk constructors to pack all elements at once,
    // avoiding the per-element insert chain overhead.
    // N == 2 uses class constructor syntax to avoid (idx, val) signature clash.
    if constexpr (N == 2) {
        if constexpr (utils::is_one_of_v<T, int4, uint4, int8, uint8, int16, uint16, int32, uint32>)
            return native_vector_type_t<T, N>(a[0], a[1]);
    }
    // N >= 4: use bulk free functions (N-arg overload distinct from 2-arg set)
    else if constexpr (N == 4) {
        if constexpr (std::is_same_v<T, int4>)
            return ::set_v4int4(a[0], a[1], a[2], a[3]);
        else if constexpr (std::is_same_v<T, uint4>)
            return ::set_v4uint4(a[0], a[1], a[2], a[3]);
        else if constexpr (std::is_same_v<T, int8>)
            return ::set_v4int8(a[0], a[1], a[2], a[3]);
        else if constexpr (std::is_same_v<T, uint8>)
            return ::set_v4uint8(a[0], a[1], a[2], a[3]);
        else if constexpr (std::is_same_v<T, int16>)
            return ::set_v4int16(a[0], a[1], a[2], a[3]);
        else if constexpr (std::is_same_v<T, uint16>)
            return ::set_v4uint16(a[0], a[1], a[2], a[3]);
    }
    else if constexpr (N == 8) {
        if constexpr (std::is_same_v<T, int4>)
            return ::set_v8int4(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
        else if constexpr (std::is_same_v<T, uint4>)
            return ::set_v8uint4(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
        else if constexpr (std::is_same_v<T, int8>)
            return ::set_v8int8(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
        else if constexpr (std::is_same_v<T, uint8>)
            return ::set_v8uint8(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
    }
    else {

    // Fallback: init + insert path for N == 16 (4-bit types only).
    auto init = [](T v) __aie_inline {
        if constexpr (std::is_same_v<T, int4>) {
            return ::set_v16int4(0, v);
        }
        else if constexpr (std::is_same_v<T, uint4>) {
            return ::set_v16uint4(0, v);
        }
    };

    auto value = init(a[0]);

    #pragma unroll
    for (unsigned i = 1; i < N; ++i) {
        value = ::insert(value, i, a[i]);
    }
    return value;

    } // else (N == 16 fallback)
}

} // namespace aie::detail

#endif // __AIE_API_DETAIL_SCALAR_PACK__HPP__
