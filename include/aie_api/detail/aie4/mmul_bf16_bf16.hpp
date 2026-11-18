// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMUL_BF16_BF16__HPP__
#define __AIE_API_DETAIL_AIE4_MMUL_BF16_BF16__HPP__

#include <array>

#include "../broadcast.hpp"
#include "../transpose.hpp"
#include "../vector_accum_cast.hpp"

namespace aie::detail {

template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits>
struct mmul_bf16_bf16;

template <typename TypeA, typename TypeB>
struct mmul_bf16_bf16<4, 8, 8, TypeA, TypeB, 32> : public C_block<TypeA, TypeB, 32, 32, 1>
{
    using vector_A_type = vector<TypeA, 32>;
    using vector_B_type = vector<TypeB, 64>;

    using C_block<TypeA, TypeB, 32, 32, 1>::C_block;

    __aie_inline
    auto ext_v4_bcast(auto v, unsigned idx) {
        if constexpr (std::is_same_v<TypeA, float16>) return ::broadcast_to_v32float16(::extract_v4float16(v, idx, true));
        else                                          return ::broadcast_to_v32bfloat16(::extract_v4bfloat16(v, idx, true));
    }

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        auto tmp_a = ::shuffle(a, T16_4x8);

        this->data = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a, 0), T16_8x4),
                                        b.template extract<8>(0).template grow_replicate<32>(), this->data, this->zero, 0, 0);

        utils::unroll_for<unsigned, 1, 8>([&](unsigned idx) __aie_inline {
            this->data = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a, idx), T16_8x4),
                                            b.template extract<8>(idx).template grow_replicate<32>(), this->data, false, 0, 0);
        });

        this->zero = false;
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        auto tmp_a = ::shuffle(a, T16_4x8);

        this->data = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a, 0), T16_8x4),
                                        b.template extract<8>(0).template grow_replicate<32>(), this->data, true, 0, 0);

        utils::unroll_for<unsigned, 1, 8>([&](unsigned idx) __aie_inline {
            this->data = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a, idx), T16_8x4),
                                            b.template extract<8>(idx).template grow_replicate<32>(), this->data, false, 0, 0);
        });

        this->zero = false;
    }
};

template <typename TypeA, typename TypeB>
struct mmul_bf16_bf16<8, 8, 8, TypeA, TypeB, 32> : public C_block<TypeA, TypeB, 32, 64, 2>
{
    using vector_A_type = vector<TypeA, 64>;
    using vector_B_type = vector<TypeB, 64>;

    using C_block<TypeA, TypeB, 32, 64, 2>::C_block;

    __aie_inline
    auto ext_v4_bcast(auto v, unsigned idx) {
        if constexpr (std::is_same_v<TypeA, float16>) return ::broadcast_to_v32float16(::extract_v4float16(v, idx, true));
        else                                          return ::broadcast_to_v32bfloat16(::extract_v4bfloat16(v, idx, true));
    }

    __aie_inline void mac(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        auto tmp_a1 = ::shuffle(a.template extract<32>(0), T16_4x8);
        auto tmp_a2 = ::shuffle(a.template extract<32>(1), T16_4x8);

        this->data[0] = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a1, 0), T16_8x4),
                                           b.template extract<8>(0).template grow_replicate<32>(), this->data[0], this->zero, 0, 0);
        this->data[1] = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a2, 0), T16_8x4),
                                           b.template extract<8>(0).template grow_replicate<32>(), this->data[1], this->zero, 0, 0);

        utils::unroll_for<unsigned, 1, 8>([&](unsigned idx) __aie_inline {
            this->data[0] = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a1, idx), T16_8x4),
                                               b.template extract<8>(idx).template grow_replicate<32>(), this->data[0], false, 0, 0);
            this->data[1] = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a2, idx), T16_8x4),
                                               b.template extract<8>(idx).template grow_replicate<32>(), this->data[1], false, 0, 0);
        });

        this->zero = false;
    }

    __aie_inline void mul(const vector_A_type &a, bool a_sign, const vector_B_type &b, bool b_sign)
    {
        auto tmp_a1 = ::shuffle(a.template extract<32>(0), T16_4x8);
        auto tmp_a2 = ::shuffle(a.template extract<32>(1), T16_4x8);

        this->data[0] = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a1, 0), T16_8x4),
                                           b.template extract<8>(0).template grow_replicate<32>(), this->data[0], true, 0, 0);
        this->data[1] = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a2, 0), T16_8x4),
                                           b.template extract<8>(0).template grow_replicate<32>(), this->data[1], true, 0, 0);

        utils::unroll_for<unsigned, 1, 8>([&](unsigned idx) __aie_inline {
            this->data[0] = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a1, idx), T16_8x4),
                                               b.template extract<8>(idx).template grow_replicate<32>(), this->data[0], false, 0, 0);
            this->data[1] = ::mac_elem_32_conf(::shuffle(ext_v4_bcast(tmp_a2, idx), T16_8x4),
                                               b.template extract<8>(idx).template grow_replicate<32>(), this->data[1], false, 0, 0);
        });

        this->zero = false;
    }
};

// Full specialization: Only active when AIE_API_NATIVE_C is defined; otherwise the intrinsic 8x8x8 specialization above is used.
#if (AIE_API_NATIVE == 1 or defined(__X86SIM__)) and defined(__AIE_API_NATIVE_C)
template <>
struct mmul_bf16_bf16<8, 8, 8, bfloat16, bfloat16, 32> : public C_block<bfloat16, bfloat16, 32, 64, 2>
{
    using vector_A_type = vector<bfloat16, 64>;
    using vector_B_type = vector<bfloat16, 64>;
    using C_block<bfloat16, bfloat16, 32, 64, 2>::C_block;

    __aie_inline void mac(const vector_A_type &a, bool /*a_sign*/, const vector_B_type &b, bool /*b_sign*/)
    {
        vector<float, 32> v0 = this->data[0].template to_vector<float>();
        vector<float, 32> v1 = this->data[1].template to_vector<float>();

        std::array<float, 64> bb;
        utils::unroll_for<unsigned, 0, 64>([&](unsigned i) __aie_inline { bb[i] = (float)b[i].get(); });

        alignas(vector_decl_align) float out0[32];
        alignas(vector_decl_align) float out1[32];

        auto row_mac = [&](unsigned i) __aie_inline {
            float aa[8];
            utils::unroll_for<unsigned, 0, 8>([&](unsigned k) __aie_inline { aa[k] = (float)a[i*8+k].get(); });
            float acc[8];
            if (i < 4) {
                utils::unroll_for<unsigned, 0, 8>([&](unsigned j) __aie_inline { acc[j] = v0[i*8+j].get(); });
            } else {
                utils::unroll_for<unsigned, 0, 8>([&](unsigned j) __aie_inline { acc[j] = v1[(i-4)*8+j].get(); });
            }
            if (this->zero)
                acc[0] = 0.0f;
            utils::unroll_for<unsigned, 0, 8>([&](unsigned k) __aie_inline {
                float ak = aa[k];
                utils::unroll_times<8>([&](unsigned j) __aie_inline {
                    acc[j] += ak * bb[k*8+j];
                });
            });
            if (i < 4) {
                utils::unroll_times<8>([&](unsigned j) __aie_inline { out0[i*8+j] = acc[j]; });
            } else {
                const unsigned r = i - 4;
                utils::unroll_times<8>([&](unsigned j) __aie_inline { out1[r*8+j] = acc[j]; });
            }
        };
        utils::unroll_for<unsigned, 0, 8>([&](unsigned i) __aie_inline { row_mac(i); });

        v0.load(out0);
        v1.load(out1);
        this->data[0].from_vector(v0);
        this->data[1].from_vector(v1);
        this->zero = false;
    }

    __aie_inline void mul(const vector_A_type &a, bool /*a_sign*/, const vector_B_type &b, bool /*b_sign*/)
    {
        this->zero = true;
        mac(a, false, b, false);
    }
};
#endif // (AIE_API_NATIVE == 1 or defined(__X86SIM__)) and defined(__AIE_API_NATIVE_C)

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, bfloat16, bfloat16, 32> : public mmul_bf16_bf16<M, K, N, bfloat16, bfloat16, 32> { using mmul_bf16_bf16<M, K, N, bfloat16, bfloat16, 32>::mmul_bf16_bf16; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N,  float16,  float16, 32> : public mmul_bf16_bf16<M, K, N,  float16,  float16, 32> { using mmul_bf16_bf16<M, K, N,  float16,  float16, 32>::mmul_bf16_bf16; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N, bfloat16,  float16, 32> : public mmul_bf16_bf16<M, K, N, bfloat16,  float16, 32> { using mmul_bf16_bf16<M, K, N, bfloat16,  float16, 32>::mmul_bf16_bf16; };

template <unsigned M, unsigned K, unsigned N>
struct mmul<M, K, N,  float16, bfloat16, 32> : public mmul_bf16_bf16<M, K, N,  float16, bfloat16, 32> { using mmul_bf16_bf16<M, K, N,  float16, bfloat16, 32>::mmul_bf16_bf16; };

}

#endif
