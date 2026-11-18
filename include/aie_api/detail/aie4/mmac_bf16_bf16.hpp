// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMAC_BF16_BF16__HPP__
#define __AIE_API_DETAIL_AIE4_MMAC_BF16_BF16__HPP__

#include "mmac_common.hpp"

namespace aie::detail {

template <unsigned M>
struct mmul<M, 32, 64, bfloat16, bfloat16, 32> : public mmac_common<M, 32, 64, bfloat16, bfloat16, 32> { using mmac_common<M, 32, 64, bfloat16, bfloat16, 32>::mmac_common; };

}

#endif

