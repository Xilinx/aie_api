// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_ARRAY_HELPERS__HPP__
#define __AIE_API_DETAIL_AIE4_ARRAY_HELPERS__HPP__

namespace aie::detail {

// Helper template functions for FIFO load-pop operations
// Primary template (not defined - causes compile error for unsupported types)
template <typename T, unsigned Elems, aie_stream_resource_in Resource>
struct fifo_ld_pop_ss;

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<int1, 128, Resource>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_unpack_v128int1_to_v128int8_staging(ch, state, idx, sign);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<int1, 128, aie_stream_resource_in::a>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_rsrca_unpack_v128int1_to_v128int8_staging(ch, state, idx, sign);
    }
};

template <> struct fifo_ld_pop_ss<int1, 128, aie_stream_resource_in::b>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_rsrcb_unpack_v128int1_to_v128int8_staging(ch, state, idx, sign);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<uint1, 128, Resource>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_unpack_v128uint1_to_v128uint8_staging(ch, state, idx, sign);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<uint1, 128, aie_stream_resource_in::a>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_rsrca_unpack_v128uint1_to_v128uint8_staging(ch, state, idx, sign);
    }
};

template <> struct fifo_ld_pop_ss<uint1, 128, aie_stream_resource_in::b>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_rsrcb_unpack_v128uint1_to_v128uint8_staging(ch, state, idx, sign);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<int2, 128, Resource>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_unpack_v128int2_to_v128int8_staging(ch, state, idx, sign);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<int2, 128, aie_stream_resource_in::a>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_rsrca_unpack_v128int2_to_v128int8_staging(ch, state, idx, sign);
    }
};

template <> struct fifo_ld_pop_ss<int2, 128, aie_stream_resource_in::b>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_rsrcb_unpack_v128int2_to_v128int8_staging(ch, state, idx, sign);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<uint2, 128, Resource>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_unpack_v128uint2_to_v128uint8_staging(ch, state, idx, sign);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<uint2, 128, aie_stream_resource_in::a>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_rsrca_unpack_v128uint2_to_v128uint8_staging(ch, state, idx, sign);
    }
};

template <> struct fifo_ld_pop_ss<uint2, 128, aie_stream_resource_in::b>
{
    void unpack_staging(unsigned ch, fifo_state_t &state, uint5_t idx, bool sign)
    {
        ::fifo_ld_pop_ss_rsrcb_unpack_v128uint2_to_v128uint8_staging(ch, state, idx, sign);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

#if __AIE_API_SMALLFP_SUPPORT__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<float6, 128, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_v128float6_to_v128float8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_v128float6_to_v128float8_staging(ch, state, idx);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<float6, 128, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_v128float6_to_v128float8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrca_v128float6_to_v128float8_staging(ch, state, idx);
    }
};

template <> struct fifo_ld_pop_ss<float6, 128, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_v128float6_to_v128float8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrcb_v128float6_to_v128float8_staging(ch, state, idx);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

#endif // __AIE_API_SMALLFP_SUPPORT__

#if __AIE_API_MX6_SUPPORT__ || __AIE_API_MXINT_SUPPORT__ || __AIE_API_MXFP_SUPPORT__

#if __AIE_ARCH__ == 40

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<mx6, 256, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_to_v256mx6(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx) { ::fifo_ld_pop_ss_to_v256mx6_staging(ch, state, idx); }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<mx6, 256, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_to_v256mx6(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrca_to_v256mx6_staging(ch, state, idx);
    }
};

template <> struct fifo_ld_pop_ss<mx6, 256, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_to_v256mx6(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrcb_to_v256mx6_staging(ch, state, idx);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<mx6b, 256, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_to_v256mx6(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_to_v256mx6b_staging(ch, state, idx);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<mx6b, 256, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_to_v256mx6(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrca_to_v256mx6b_staging(ch, state, idx);
    }
};

template <> struct fifo_ld_pop_ss<mx6b, 256, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_to_v256mx6(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrcb_to_v256mx6b_staging(ch, state, idx);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

#elif __AIE_ARCH__ == 42

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<mxfp4, 128, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_v128mxfp4_to_v128mxfp8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
#if __AIE_API_MXFP4_FULL_INTR_SUPPORT__
    {
        ::fifo_ld_pop_ss_v128mxfp4_to_v128mxfp8_staging(ch, state, idx);
    }
#else
    = delete;
#endif // __AIE_API_MXFP4_FULL_INTR_SUPPORT__
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<mxfp4, 128, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_v128mxfp4_to_v128mxfp8(ch, state); }
    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
#if __AIE_API_MXFP4_FULL_INTR_SUPPORT__
    {
        ::fifo_ld_pop_ss_rsrca_v128mxfp4_to_v128mxfp8_staging(ch, state, idx);
    }
#else
    = delete;
#endif // __AIE_API_MXFP4_FULL_INTR_SUPPORT__
};

template <> struct fifo_ld_pop_ss<mxfp4, 128, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_v128mxfp4_to_v128mxfp8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
#if __AIE_API_MXFP4_FULL_INTR_SUPPORT__
    {
        ::fifo_ld_pop_ss_rsrcb_v128mxfp4_to_v128mxfp8_staging(ch, state, idx);
    }
#else
    = delete;
#endif // __AIE_API_MXFP4_FULL_INTR_SUPPORT__
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<mxfp6, 128, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_v128mxfp6_to_v128mxfp8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_v128mxfp6_to_v128mxfp8_staging(ch, state, idx);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<mxfp6, 128, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_v128mxfp6_to_v128mxfp8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrca_v128mxfp6_to_v128mxfp8_staging(ch, state, idx);
    }
};

template <> struct fifo_ld_pop_ss<mxfp6, 128, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_v128mxfp6_to_v128mxfp8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrcb_v128mxfp6_to_v128mxfp8_staging(ch, state, idx);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<mxfp8, 128, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_to_v128mxfp8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_to_v128mxfp8_staging(ch, state, idx);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<mxfp8, 128, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_to_v128mxfp8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrca_to_v128mxfp8_staging(ch, state, idx);
    }
};

template <> struct fifo_ld_pop_ss<mxfp8, 128, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_to_v128mxfp8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrcb_to_v128mxfp8_staging(ch, state, idx);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<mxint8_ebs8, 128, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_to_v128mxint8_ebs8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_to_v128mxint8_ebs8_staging(ch, state, idx);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<mxint8_ebs8, 128, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_to_v128mxint8_ebs8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrca_to_v128mxint8_ebs8_staging(ch, state, idx);
    }
};

template <> struct fifo_ld_pop_ss<mxint8_ebs8, 128, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_to_v128mxint8_ebs8(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrcb_to_v128mxint8_ebs8_staging(ch, state, idx);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<mxint8_ebs16, 128, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_to_v128mxint8_ebs16(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_to_v128mxint8_ebs16_staging(ch, state, idx);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<mxint8_ebs16, 128, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_to_v128mxint8_ebs16(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrca_to_v128mxint8_ebs16_staging(ch, state, idx);
    }
};

template <> struct fifo_ld_pop_ss<mxint8_ebs16, 128, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_to_v128mxint8_ebs16(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrcb_to_v128mxint8_ebs16_staging(ch, state, idx);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

template <aie_stream_resource_in Resource>
struct fifo_ld_pop_ss<mxint8_ebs32, 128, Resource>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_to_v128mxint8_ebs32(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_to_v128mxint8_ebs32_staging(ch, state, idx);
    }
};

#if __AIE_API_PARALLEL_FIFO_STREAMS__
template <> struct fifo_ld_pop_ss<mxint8_ebs32, 128, aie_stream_resource_in::a>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrca_to_v128mxint8_ebs32(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrca_to_v128mxint8_ebs32_staging(ch, state, idx);
    }
};

template <> struct fifo_ld_pop_ss<mxint8_ebs32, 128, aie_stream_resource_in::b>
{
    static auto read(unsigned ch, fifo_state_t &state) { return ::fifo_ld_pop_ss_rsrcb_to_v128mxint8_ebs32(ch, state); }

    static void staging(unsigned ch, fifo_state_t &state, uint5_t idx)
    {
        ::fifo_ld_pop_ss_rsrcb_to_v128mxint8_ebs32_staging(ch, state, idx);
    }
};
#endif // __AIE_API_PARALLEL_FIFO_STREAMS__

#endif // __AIE_ARCH__

#endif // __AIE_API_MX6_SUPPORT__ || __AIE_API_MXINT_SUPPORT__ || __AIE_API_MXFP_SUPPORT__

} // namespace aie::detail

#endif // __AIE_API_DETAIL_AIE4_ARRAY_HELPERS__HPP__

