// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE2_TILE__HPP__
#define __AIE_API_DETAIL_AIE2_TILE__HPP__

#include "../../aie_types.hpp"
#include "../config.hpp"

namespace aie::detail {

struct tile_id_hw
{
    union
    {
        int data;

        struct
        {
            unsigned row       : 5;
            unsigned reserved1 : 11;
            unsigned col       : 7;
            unsigned reserved2 : 9;
        } coord;
    };
};

class tile
{
private:
#if defined(__AIE_DEVICE_MEM_TILE_ROWS__) && defined(__AIE_DEVICE_SHIM_ROWS__)
    static constexpr uint16_t compute_row_offset = __AIE_DEVICE_MEM_TILE_ROWS__ + __AIE_DEVICE_SHIM_ROWS__;
#else
    // CRVO-11006: Legacy fallback — assumes a fixed layout per architecture.
    // Will be removed once aiecompiler injects __AIE_DEVICE_MEM_TILE_ROWS__ and __AIE_DEVICE_SHIM_ROWS__.
    static constexpr uint16_t compute_row_offset = arch::is(arch::XDNA2, arch::AIE_4A, arch::XDNA3) ? 2 : 3;
#endif

    __aie_inline
    constexpr tile() {}

public:
    __aie_inline
    tile_id global_id() const
    {
        const tile_id_hw id_hw = { get_coreid() };
        const tile_id ret      = { uint16_t(id_hw.coord.row), uint16_t(id_hw.coord.col) };

        return ret;
    }

    __aie_inline
    tile_id id() const
    {
        const tile_id gid = global_id();
        const tile_id ret = { uint16_t(gid.row - compute_row_offset), gid.col };

        return ret;
    }

    __aie_inline
    uint64_t cycles() const
    {
        return ::get_cycles();
    }

    __aie_inline
    static tile current()
    {
        return tile();
    }

    __aie_inline
    void set_saturation(saturation_mode mode)
    {
        ::set_satmode((unsigned)mode);
    }

    __aie_inline
    saturation_mode get_saturation() const
    {
        return (saturation_mode)::get_satmode();
    }

    __aie_inline
    void set_rounding(rounding_mode mode)
    {
        ::set_rnd((unsigned)mode);
    }

    __aie_inline
    rounding_mode get_rounding() const
    {
        return (rounding_mode)::get_rnd();
    }

#if __AIE_ARCH__ == 42
    __aie_inline
    void set_rounding_seeds(vector<uint32, 8> seeds)
    {
#if !__AIECC__ //FIXME: do nothing for peano at the moment
#   if __AIE_API_ROUNDING_SEED__
        ::st_rnd_set_seed(seeds);
#   else
        ::me_primitive::st_rnd_set_seed(seeds);
#   endif
#endif
    }
#endif
};

}

#endif
