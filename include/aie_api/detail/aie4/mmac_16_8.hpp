// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMAC_16_8__HPP__
#define __AIE_API_DETAIL_AIE4_MMAC_16_8__HPP__

#include "../vector.hpp"
#include "../../utils.hpp"

namespace aie::detail {

template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits>
struct mmac_16_8;

template <typename TypeA, typename TypeB>
struct mmac_16_8<32, 64, 64, TypeA, TypeB, 32> : public C_block_mmac<TypeA, TypeB, 32, /*Elems=*/64, /*NumAccums=*/64>
{   
    static constexpr unsigned M = 32u;
    static constexpr unsigned K = 64u;
    static constexpr unsigned N = 64u;

    static constexpr unsigned NumAccums = 64;
    static constexpr unsigned Elems     = 64;
    static constexpr unsigned num_blocks = NumAccums / 32;

    uint5_t idx_0 = 0;
    uint5_t idx_1 = 0;
    uint5_t idx_rval_callback_0 = 0;
    uint5_t idx_rval_callback_1 = 0;
    uint5_t idx_lval_callback_0 = 0;
    uint5_t idx_lval_callback_1 = 0;

    using C_block_mmac<TypeA, TypeB, 32, Elems, NumAccums>::C_block_mmac;
    using C_block_mmac<TypeA, TypeB, 32, Elems, NumAccums>::C_block_mmac::insert_to_staging;
    using typename C_block_mmac<TypeA, TypeB, 32, Elems, NumAccums>::C_block_mmac::indexed_accum_block_type;
    using typename C_block_mmac<TypeA, TypeB, 32, Elems, NumAccums>::C_block_mmac::accum_type;
    using accum_type_partial_result = accum<acc64, 16>;

    static constexpr unsigned read_size_A  = M * K / 32u;
    static constexpr unsigned read_size_B  = K * N / 32u;
    static constexpr unsigned write_size_C = accum_type_partial_result::size();

    static constexpr auto staging_to_matrix()
    {
        if constexpr (std::is_same_v<TypeB, int8>)   { ::staging_to_matrix_m64x64int8();   }
    };

    static __aie_inline auto mac_operation(auto accum, auto a, auto a_sign, auto b_sign, bool zero_acc) {
        return ::mac_conf(a, a_sign, b_sign, accum, zero_acc);
    }

    template <bool omit_compute = false, typename vector_A_source, typename vector_B_source, typename Fn1, typename Fn2>
    __aie_inline
    void macmul(vector_A_source &a, vector_B_source &b, bool a_sign, bool b_sign, const mmac_opts& opts, const mmac_callbacks<Fn1, Fn2>& callbacks, bool zero_acc)  {

        if (pipelined_logic_check(opts.load_b)) {
            for (unsigned i = 0; i < 32; ++i) {
                insert_to_staging(b, b_sign);
            }
        }

        auto user_pre_callback = [&](auto idx) __aie_inline {
            constexpr bool is_callback_no_param_return_accum = std::is_invocable_r_v<accum_type, decltype(callbacks.pre)>;

            if (pipelined_logic_check(opts.invoke_pre_callback)) {
                if constexpr(is_callback_no_param_return_accum) {
                    this->data[0][idx_lval_callback_0++] = chess_duplicate(callbacks.pre());
                    this->data[1][idx_lval_callback_1++] = chess_duplicate(callbacks.pre());
                }
            }
        };

        auto user_callback = [&](auto idx) __aie_inline {
            constexpr bool is_callback_with_accum_part_res = std::is_invocable_v<decltype(callbacks.post), accum_type_partial_result>;
            constexpr bool is_callback_with_accum_pair = std::is_invocable_v<decltype(callbacks.post), std::pair<accum_type, accum_type>>;

            if (pipelined_logic_check(opts.invoke_callback)) {
                auto acc_lo = accum_type(this->data[0][idx_rval_callback_0++]);
                auto acc_hi = accum_type(this->data[1][idx_rval_callback_1++]);
            
                if constexpr (is_callback_with_accum_part_res) {

                    for ( unsigned p = 0; p < 4; p++ ) {

                        vector<int32, 16> lo = (v16int32) acc_lo.template extract<16>(p);
                        vector<int32, 16> hi = (v16int32) acc_hi.template extract<16>(p);

                        accum_type_partial_result acc = ::mul_elem_16(lo, 1);                    
                        acc = ::mac_elem_16_conf(hi, 256, acc, false, false, false);

                        callbacks.post(acc);  // Invoke callbacks.post with each partial result
                    }
                } else if constexpr (is_callback_with_accum_pair) {
                    callbacks.post(std::make_pair(acc_lo, acc_hi));
                }
            }
        };

        auto w_prefetch_func = [&](auto idx) __aie_inline {
            if (pipelined_logic_check(opts.prefetch_b)) {
                insert_to_staging(b, b_sign);
            }
        };

        auto mac_func = [&](auto idx) __aie_inline {
            indexed_accum_block_type chess_storage( EM0 ) temp0 __aie_relaxed_element_extract = this->data[0];  this->data[0] = chess_copy(temp0);
            indexed_accum_block_type chess_storage( EM1 ) temp1 __aie_relaxed_element_extract = this->data[1];  this->data[1] = chess_copy(temp1);

            if constexpr (!omit_compute) {
                auto a_row = a.pop();

                auto [a0_, a1_] = a_row.template cast_to<int8>().template split<64>();
                auto [a0, a1] = interleave_unzip<int8, 64>::run( a0_, a1_, 1 );

                this->data[0][idx_0] = mac_operation(this->data[0][idx_0], a0, /*a_sign=*/false, b_sign, zero_acc);
                idx_0++;

                this->data[1][idx_1] = mac_operation(this->data[1][idx_1], a1, a_sign, b_sign, zero_acc);
                idx_1++;
            }
        };

        auto mac_w_prefetch_func = [&](auto idx) __aie_inline {
            mac_func(idx);
            w_prefetch_func(idx);
        };

        auto mac_w_prefetch_func_double = [&](auto idx) __aie_inline {
            mac_func(2*idx);
            mac_func(2*idx+1);
            w_prefetch_func(2*idx);
            w_prefetch_func(2*idx+1);
        };

        if (pipelined_logic_check(opts.commit_b)) {
            staging_to_matrix();
        }

        if (pipelined_logic_check(opts.callback_conf == aie::mmac_callback_conf::one_per_two_ops)) {
            if (pipelined_logic_check(opts.invoke_callback && opts.invoke_pre_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 4, .peel_back = 0}, aie::loop_options{.peel_front = 2, .peel_back = 2}, aie::loop_options{.peel_front = 0, .peel_back = 4}>(NumAccums/num_blocks/2, user_pre_callback, mac_w_prefetch_func_double, user_callback);
            } else if (pipelined_logic_check(opts.invoke_pre_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 3, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 3}>(NumAccums/num_blocks/2, user_pre_callback, mac_w_prefetch_func_double);
            } else if (pipelined_logic_check(opts.invoke_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 3, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 3}>(NumAccums/num_blocks/2, mac_w_prefetch_func_double, user_callback);
            } else {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 2}>(NumAccums/num_blocks, mac_func, w_prefetch_func);
            }
        } else {
            if (pipelined_logic_check(opts.invoke_callback && opts.invoke_pre_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 4, .peel_back = 0}, aie::loop_options{.peel_front = 2, .peel_back = 2}, aie::loop_options{.peel_front = 0, .peel_back = 4}>(NumAccums/num_blocks, user_pre_callback, mac_w_prefetch_func, user_callback);
            } else if (pipelined_logic_check(opts.invoke_pre_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 3, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 3}>(NumAccums/num_blocks, user_pre_callback, mac_w_prefetch_func);
            } else if (pipelined_logic_check(opts.invoke_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 3, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 3}>(NumAccums/num_blocks, mac_w_prefetch_func, user_callback);
            } else {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 2}>(NumAccums/num_blocks, mac_func, w_prefetch_func);
            }
        }

        if constexpr (!omit_compute) {
            this->zero = false;
        }
    }

    template <typename vector_B_source>
    __aie_inline
    void prime(vector_B_source &b, bool b_sign)
    {
        for (unsigned i = 0; i < 32; ++i) {
            insert_to_staging(b, b_sign);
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
struct mmul<32, 64, 64, int16, int8, 32> : public mmac_16_8<32, 64, 64, int16, int8, 32> { using mmac_16_8<32, 64, 64, int16, int8, 32>::mmac_16_8; };

}

#endif


