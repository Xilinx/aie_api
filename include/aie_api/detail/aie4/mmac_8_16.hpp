// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMAC_8_16__HPP__
#define __AIE_API_DETAIL_AIE4_MMAC_8_16__HPP__

#include "../vector.hpp"
#include "../../utils.hpp"

namespace aie::detail {

template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits>
struct mmac_8_16;


template <unsigned K, typename TypeA, typename TypeB>
struct mmac_8_16<1, K, 64, TypeA, TypeB, 32> : public C_block_mmac<TypeA, TypeB, 32, /*Elems=*/64, /*NumRows=*/64>
{
    static constexpr unsigned N = 64u;
    static constexpr unsigned NumRows = 64; // use all 64 accumulators in order to reserve both banks
    static constexpr unsigned Elems = 64;

    uint5_t idx_0 = 0;
    uint5_t idx_1 = 0;
    uint5_t idx_rval_callback = 0;
    uint5_t idx_lval_callback = 0;

    using C_block_mmac<TypeA, TypeB, 32, Elems, NumRows>::C_block_mmac;
    using typename C_block_mmac<TypeA, TypeB, 32, Elems, NumRows>::C_block_mmac::indexed_accum_block_type;
    using typename C_block_mmac<TypeA, TypeB, 32, Elems, NumRows>::C_block_mmac::accum_type;
    using accum_type_partial_result = accum_type; // Partial results correspond to the MMAC accums
    
    static constexpr unsigned read_size_A  = 32;
    static constexpr unsigned read_size_B  = K * N / 32u / 2u;
    static constexpr unsigned write_size_C = accum_type_partial_result::size();

    static constexpr auto staging_to_matrix()
    {
        { ::staging_to_matrix_m64x64int8(); }
    };

    static __aie_inline auto mac_operation(auto accum, auto a, auto a_sign, auto b_sign, bool zero_acc)
    {
        return ::mac_conf(a, a_sign, b_sign, accum, zero_acc);    
    }

    template <bool omit_compute = false, typename vector_A_source, typename vector_B_source, typename Fn1, typename Fn2>
    __aie_inline
    void macmul(vector_A_source &a, vector_B_source &b, bool a_sign, bool b_sign, const mmac_opts& opts, const mmac_callbacks<Fn1, Fn2>& callbacks, bool zero_acc)
    {
        // prefetch of B is not possible as there are too few MMAC operations with
        // which to parallelize it
        REQUIRES_MSG(!opts.prefetch_b, "Prefetch of B is not possible");
        REQUIRES_MSG(opts.callback_conf == aie::mmac_callback_conf::one_per_op, "Require one callback per MMAC operation");

        if (pipelined_logic_check(opts.load_b)) {
            for (unsigned i = 0; i < 32; ++i) {
                ::insert_staging(b.pop().template cast_to<int8>(), this->b_idx++);
            }
        }

        auto mac_func = [&](auto idx) __aie_inline {
            if constexpr (!omit_compute) {
                auto a_row = (v32uint8) a.pop();
                vector<TypeA, 32> zeroVec = zeros<TypeA,32>::run();

                auto [lo_a, lo_b] = interleave_zip<TypeA, 32>::run(a_row, zeroVec, 1);
                auto [hi_a, hi_b] = interleave_zip<TypeA, 32>::run(zeroVec, a_row, 1);

                this->data[0][idx_0] = mac_operation(this->data[0][idx_0], ::concat(lo_a, lo_b), a_sign, false, zero_acc);
                this->data[1][idx_1] = mac_operation(this->data[1][idx_1], ::concat(hi_a, hi_b), a_sign, b_sign, zero_acc);
            }
        };

        auto user_pre_callback = [&](auto idx) __aie_inline {
            constexpr bool is_callback_no_param_return_accum = std::is_invocable_r_v<accum_type, decltype(callbacks.pre)>;

            if (pipelined_logic_check(opts.invoke_pre_callback)) {
                if constexpr(is_callback_no_param_return_accum) {
                    this->data[0][idx_lval_callback] = chess_duplicate(callbacks.pre());
                    this->data[1][idx_lval_callback] = chess_duplicate(callbacks.pre());
                }
            }
        };

        auto user_callback = [&](auto idx) __aie_inline {
            constexpr bool is_callback_with_one_accum = std::is_invocable_v<decltype(callbacks.post), accum_type>;
            constexpr bool is_callback_with_accum_pair = std::is_invocable_v<decltype(callbacks.post), std::pair<accum_type, accum_type>>;

            //FIXME: CRVO-11686
            indexed_accum_block_type chess_storage( EM0 ) temp0 __aie_relaxed_element_extract = this->data[0];  this->data[0] = chess_copy(temp0);
            indexed_accum_block_type chess_storage( EM1 ) temp1 __aie_relaxed_element_extract = this->data[1];  this->data[1] = chess_copy(temp1);

            if (pipelined_logic_check(opts.invoke_callback)) {

                auto accum_0 = accum_type(this->data[0][idx_rval_callback]);
                auto accum_1 = accum_type(this->data[1][idx_rval_callback]);

                if constexpr (is_callback_with_one_accum) {
                    // FIXME: Use of chess_opt_out is needed for functional correctness CRVO-12232
                    callbacks.post(chess_opt_out(accum_0));
                    callbacks.post(chess_opt_out(accum_1));
                } else if constexpr(is_callback_with_accum_pair) {
                    callbacks.post(std::make_pair(chess_opt_out(accum_0), chess_opt_out(accum_1)));
                }
            }
        };

        if (pipelined_logic_check(opts.commit_b)) {
            staging_to_matrix();
        }

        user_pre_callback(0);
        mac_func(0);
        user_callback(0);

        if constexpr (!omit_compute) {
            this->zero = false;
        }
    }

    template <typename vector_B_source>
    __aie_inline
    void prime(vector_B_source &b, bool b_sign)
    {
        for (unsigned i = 0; i < 32; ++i) {
            ::insert_staging(b.pop().template cast_to<int8>(), this->b_idx++);
        }
    }

    template <typename vector_B_source>
    __aie_inline
    void prime(vector_B_source &b, bool b_sign, const aie::mmac_prime_opts& opts, auto callback)
    {
        // Construct mmac_opts from mmac_prime_opts
        const mmac_opts mmac_options{
            .load_b = false,
            .prefetch_b = true,
            .commit_b = false,
            .invoke_callback = false,
            .invoke_pre_callback = opts.invoke_callback,
            .callback_conf = opts.callback_conf
        };

        macmul</*omit_compute=*/true>(b, b, false, b_sign, mmac_options, mmac_callbacks{callback, []() {}}, /*zero_acc=*/false);
    }

    template <typename vector_A_source, typename vector_B_source, typename Fn1, typename Fn2>
    __aie_inline
    void mac(vector_A_source &a, vector_B_source &b, bool a_sign, bool b_sign, const mmac_opts& opts = {}, const mmac_callbacks<Fn1, Fn2>& callbacks = {[](){}, [](){}})
    {
        macmul(a, b, a_sign, b_sign, opts, callbacks, /*zero_acc=*/this->zero);
    }

    template <typename vector_A_source, typename vector_B_source, typename Fn1, typename Fn2>
    __aie_inline
    void mul(vector_A_source &a, vector_B_source &b, bool a_sign, bool b_sign, const mmac_opts& opts = {}, const mmac_callbacks<Fn1, Fn2>& callbacks = {[](){}, [](){}})
    {
        macmul(a, b, a_sign, b_sign, opts, callbacks, /*zero_acc=*/true);
    }
};


template <>
struct mmul<1, 32, 64, uint8, int16, 32> : public mmac_8_16<1, 32, 64, uint8, int16, 32> { using  mmac_8_16<1, 32, 64, uint8, int16, 32>::mmac_8_16; };

}

#endif


