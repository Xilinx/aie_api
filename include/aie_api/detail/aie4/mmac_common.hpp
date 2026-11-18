// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_MMAC_COMMON__HPP__
#define __AIE_API_DETAIL_AIE4_MMAC_COMMON__HPP__

#include "../vector.hpp"
#include "../../utils.hpp"

namespace aie::detail {

template <unsigned M, unsigned K, unsigned N, typename TypeA, typename TypeB, unsigned AccumBits>
struct mmac_common;

template <typename T> struct staging_to_matrix;
#if __AIE_API_SMALLINT_SUPPORT__
template <>           struct staging_to_matrix<    int1> { static void run() __aie_inline { ::staging_to_matrix_m64x64int8();     } };
template <>           struct staging_to_matrix<   uint1> { static void run() __aie_inline { ::staging_to_matrix_m64x64uint8();    } };
template <>           struct staging_to_matrix<    int2> { static void run() __aie_inline { ::staging_to_matrix_m64x64int8();     } };
template <>           struct staging_to_matrix<   uint2> { static void run() __aie_inline { ::staging_to_matrix_m64x64uint8();    } };
#endif
template <>           struct staging_to_matrix<    int4> { static void run() __aie_inline { ::staging_to_matrix_m128x64int4();    } };
template <>           struct staging_to_matrix<   uint4> { static void run() __aie_inline { ::staging_to_matrix_m128x64uint4();   } };
template <>           struct staging_to_matrix<    int8> { static void run() __aie_inline { ::staging_to_matrix_m64x64int8();     } };
template <>           struct staging_to_matrix<   uint8> { static void run() __aie_inline { ::staging_to_matrix_m64x64uint8();    } };
template <>           struct staging_to_matrix<  float8> { static void run() __aie_inline { ::staging_to_matrix_m64x64float8();   } };
#if __AIE_API_SMALLFP_SUPPORT__
template <>           struct staging_to_matrix<  float4> { static void run() __aie_inline { ::staging_to_matrix_m64x64float8();   } };
template <>           struct staging_to_matrix<  float6> { static void run() __aie_inline { ::staging_to_matrix_m64x64float8();   } };
#endif
#if __AIE_ARCH__ == 42
template <>           struct staging_to_matrix<bfloat16> { static void run() __aie_inline { ::staging_to_matrix_m32x64bfloat16(); } };
#endif
#if __AIE_API_MX6_SUPPORT__
template <>           struct staging_to_matrix<     mx6> { static void run() __aie_inline { ::staging_to_matrix_m128x64mx6();  } };
template <>           struct staging_to_matrix<    mx6b> { static void run() __aie_inline { ::staging_to_matrix_m128x64mx6b(); } };
#endif
#if __AIE_API_MXINT_SUPPORT__
template <>           struct staging_to_matrix<mxint8_ebs8 > { static void run() __aie_inline { ::staging_to_matrix_m64x64mxint8_ebs8();   } };
template <>           struct staging_to_matrix<mxint8_ebs16> { static void run() __aie_inline { ::staging_to_matrix_m64x64mxint8_ebs16();  } };
template <>           struct staging_to_matrix<mxint8_ebs32> { static void run() __aie_inline { ::staging_to_matrix_m64x64mxint8_ebs32();  } };
#endif
#if __AIE_API_MXFP_SUPPORT__
template <>           struct staging_to_matrix<       mxfp4> { static void run() __aie_inline { ::staging_to_matrix_m64x64mxfp8();  } };
template <>           struct staging_to_matrix<       mxfp6> { static void run() __aie_inline { ::staging_to_matrix_m64x64mxfp8();  } };
template <>           struct staging_to_matrix<       mxfp8> { static void run() __aie_inline { ::staging_to_matrix_m64x64mxfp8();  } };
#endif


template <unsigned M, unsigned K, typename TypeA, typename TypeB>
struct mmac_common<M, K, 64, TypeA, TypeB, 32> : public C_block_mmac<TypeA, TypeB, 32, /*Elems=*/64, /*NumRows=*/M>
{
    static constexpr unsigned N = 64u;

    static_assert(M == 64 || (M == 32 && !utils::is_one_of_v<TypeA, float4, float6, mxfp4, mxfp6, mxfp8,
                                                                    mxint8_ebs8, mxint8_ebs16, mxint8_ebs32>), "M size is restricted");

    static constexpr unsigned NumRows = M;
    static constexpr unsigned Elems   = 64;
    static constexpr unsigned num_blocks = NumRows / 32;

    uint5_t idx_0 = 0;
    uint5_t idx_1 = 0;
    uint5_t idx_rval_callback_0 = 0;
    uint5_t idx_rval_callback_1 = 0;
    uint5_t idx_lval_callback_0 = 0;
    uint5_t idx_lval_callback_1 = 0;

    using C_block_mmac<TypeA, TypeB, 32, Elems, NumRows>::C_block_mmac;
    using C_block_mmac<TypeA, TypeB, 32, Elems, NumRows>::C_block_mmac::insert_to_staging;
    using typename C_block_mmac<TypeA, TypeB, 32, Elems, NumRows>::C_block_mmac::indexed_accum_block_type;
    using typename C_block_mmac<TypeA, TypeB, 32, Elems, NumRows>::C_block_mmac::accum_type;
    using accum_type_partial_result = accum_type; // Partial results correspond to the MMAC accums
    using accum_type_half = accum<typename accum_type::value_type, accum_type::size() / 2>; // Half the elements of accum_type
    
    static constexpr unsigned num_reads_A = is_valid_block_type<TypeA>::value
#if __AIE_API_SMALLFP_SUPPORT__
                                            || utils::is_one_of_v<TypeA, float4, float6>
#endif
                                              ? 1
                                              : 2;
    static constexpr unsigned read_size_A  = M * K / 32u / num_reads_A;
    static constexpr unsigned read_size_B  = K * N / 32u;
    static constexpr unsigned write_size_C = accum_type_partial_result::size();

    static __aie_inline auto mac_operation(auto acc, auto a, auto a_sign, auto b_sign, bool zero_acc)
    {
        if constexpr (is_floating_point_v<TypeA> && is_floating_point_v<TypeB>) {
            return ::mac_conf(a, acc, zero_acc);
        } else {
            return ::mac_conf(a, a_sign, b_sign, acc, zero_acc);
        }
    }

    template <bool omit_compute = false, typename vector_A_source, typename vector_B_source, typename Fn1, typename Fn2>
    __aie_inline
    void macmul(vector_A_source &a, vector_B_source &b, bool a_sign, bool b_sign, const mmac_opts& opts, const mmac_callbacks<Fn1, Fn2>& callbacks, bool zero_acc)
    {
        if (pipelined_logic_check(opts.load_b)) {
            for (unsigned i = 0; i < 32; ++i) {
                insert_to_staging(b, b_sign);
            }
        }

        auto w_prefetch_func = [&](auto idx) __aie_inline {
            if (pipelined_logic_check(opts.prefetch_b)) {
                insert_to_staging(b, b_sign);
            }
        };

        auto mac_func = [&](auto idx) __aie_inline {

            if constexpr (!omit_compute) {

#if __AIE_API_SMALLFP_SUPPORT__ || __AIE_API_MXINT_SUPPORT__ || __AIE_API_MXFP_SUPPORT__
                if constexpr (utils::is_one_of_v<typename vector_A_source::elem_type
#if __AIE_API_SMALLFP_SUPPORT__
                                                , float4, float6
#endif
#if __AIE_API_MXINT_SUPPORT__
                                                , mxint8_ebs8, mxint8_ebs16, mxint8_ebs32
#endif
#if __AIE_API_MXFP_SUPPORT__
                                                , mxfp4, mxfp6, mxfp8
#endif
                                                >)
                {
                    // Read and unpack 128 elements and split it into two lines of a,
                    // one for each MMAC accumulator
                    auto data_in = a.pop();

                    auto a0 = data_in.template extract<read_size_A / 2>(0);
                    auto a1 = data_in.template extract<read_size_A / 2>(1);

                    this->data[0][idx_0] = mac_operation(this->data[0][idx_0], a0, a_sign, b_sign, zero_acc);
                    idx_0++;

                    this->data[1][idx_1] = mac_operation(this->data[1][idx_1], a1, a_sign, b_sign, zero_acc);
                    idx_1++;
                }
                else
    #endif
    #if __AIE_API_MX6_SUPPORT__
                if constexpr (utils::is_one_of_v<typename vector_A_source::elem_type, mx6, mx6b>) {
                    // Read and unpack 128 elements and split it into two lines of a,
                    // one for each MMAC accumulator
                    aie::block_vector<TypeA, read_size_A> data_in = a.pop();

                    auto a0 = data_in.template extract<read_size_A / 2>(0);
                    auto a1 = data_in.template extract<read_size_A / 2>(1);

                    this->data[0][idx_0] = mac_operation(this->data[0][idx_0], a0, a_sign, b_sign, zero_acc);
                    idx_0++;

                    this->data[1][idx_1] = mac_operation(this->data[1][idx_1], a1, a_sign, b_sign, zero_acc);
                    idx_1++;
                }
                else
    #endif
                {
                    using vector_type_a = decltype(a.pop());
                    static constexpr bool wide_a_vector = (vector_type_a::size() == read_size_A * 2);

                    if constexpr (wide_a_vector) {

                        // read twice the number of elements and execute a MMAC instruction with each half
                        // Only possible with 2 accum blocks
                        static_assert(num_blocks == 2);

                        auto data_in = a.pop();
                        auto a0 = data_in.template extract<vector_type_a::size()/2>(0);
                        auto a1 = data_in.template extract<vector_type_a::size()/2>(1);

                        this->data[0][idx_0] = mac_operation(this->data[0][idx_0], a0, a_sign, b_sign, zero_acc);
                        idx_0++;

                        this->data[1][idx_1] = mac_operation(this->data[1][idx_1], a1, a_sign, b_sign, zero_acc);
                        idx_1++;
                    } else {

                        static_assert(vector_type_a::size() == read_size_A);

                        this->data[0][idx_0] = mac_operation(this->data[0][idx_0], a.pop(), a_sign, b_sign, zero_acc);
                        idx_0++;

                        if constexpr (num_blocks == 2) {
                            this->data[1][idx_1] = mac_operation(this->data[1][idx_1], a.pop(), a_sign, b_sign, zero_acc);
                            idx_1++;
                        }
                    }
                }
            }

            if constexpr (num_blocks == 2) {
                //FIXME: CRVO-11686
                indexed_accum_block_type chess_storage( EM0 ) temp0 __aie_relaxed_element_extract = this->data[0];  this->data[0] = chess_copy(temp0);
                indexed_accum_block_type chess_storage( EM1 ) temp1 __aie_relaxed_element_extract = this->data[1];  this->data[1] = chess_copy(temp1);
            } else  {
                indexed_accum_block_type temp0 __aie_relaxed_element_extract = this->data[0];  this->data[0] = chess_copy(temp0);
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

        auto user_pre_callback = [&](auto idx) __aie_inline {
            constexpr bool is_callback_no_param_return_accum = std::is_invocable_r_v<accum_type, decltype(callbacks.pre)>;
            constexpr bool is_callback_no_param_return_accum_half_pair = std::is_invocable_r_v<std::pair<accum_type_half, accum_type_half>, decltype(callbacks.pre)>;
            constexpr bool is_callback_return_accum = std::is_invocable_r_v<accum_type, decltype(callbacks.pre), accum_type>;
            constexpr bool is_callback_with_accum_pair = std::is_invocable_r_v<void, decltype(callbacks.pre), std::pair<accum_type, accum_type>>;

            constexpr bool is_callback_with_accum_pair_with_index_return_accum_half_pair = std::is_invocable_r_v<std::pair<accum_type_half, accum_type_half>, decltype(callbacks.pre), std::pair<accum_type, accum_type>, decltype(idx)>;
            constexpr bool is_callback_with_accum_pair_with_index = std::is_invocable_r_v<void, decltype(callbacks.pre), std::pair<accum_type, accum_type>, decltype(idx)>;


            if (pipelined_logic_check(opts.invoke_pre_callback)) {

                if constexpr (is_callback_with_accum_pair_with_index_return_accum_half_pair) {

                    if constexpr (num_blocks == 2) {
                        auto accum_0 = accum_type(this->data[0][idx_rval_callback_0++]);
                        auto accum_1 = accum_type(this->data[1][idx_rval_callback_1++]);
                        auto accum_half_pair = callbacks.pre(std::make_pair(accum_0, accum_1), idx);

                        this->data[0] = ::insert(this->data[0], idx_lval_callback_0, 0, accum_half_pair.first);
                        this->data[1] = ::insert(this->data[1], idx_lval_callback_1, 0, accum_half_pair.first);
                        this->data[0] = ::insert(this->data[0], idx_lval_callback_0, 1, accum_half_pair.second);
                        this->data[1] = ::insert(this->data[1], idx_lval_callback_1, 1, accum_half_pair.second);
                        idx_lval_callback_0++;
                        idx_lval_callback_1++;
                    } else {
                        UNREACHABLE_MSG("Callback with accum pair not supported for single block MMAC");
                    }
                } else if constexpr (is_callback_with_accum_pair_with_index) {
                    if constexpr (num_blocks == 2) {
                        auto accum_0 = accum_type(this->data[0][idx_rval_callback_0++]);
                        auto accum_1 = accum_type(this->data[1][idx_rval_callback_1++]);
                        callbacks.pre(std::make_pair(accum_0, accum_1), idx);
                    } else {
                        UNREACHABLE_MSG("Callback with accum pair not supported for single block MMAC");
                    }
                } else if constexpr(is_callback_return_accum) {
                    auto accum_0 = accum_type(this->data[0][idx_rval_callback_0++]);
                    this->data[0][idx_lval_callback_0++] = chess_duplicate(callbacks.pre(accum_0));
                    if constexpr (num_blocks == 2) {
                        auto accum_1 = accum_type(this->data[1][idx_rval_callback_1++]);
                        this->data[1][idx_lval_callback_1++] = chess_duplicate(callbacks.pre(accum_1));
                    }
                } else if constexpr(is_callback_no_param_return_accum) {
                    this->data[0][idx_lval_callback_0++] = chess_duplicate(callbacks.pre());
                    if constexpr (num_blocks == 2) {
                        this->data[1][idx_lval_callback_1++] = chess_duplicate(callbacks.pre());
                    }
                } else if constexpr(is_callback_no_param_return_accum_half_pair) {
                    if constexpr (num_blocks == 2) {
                        auto accum_half_pair = callbacks.pre();

                        this->data[0] = ::insert(this->data[0], idx_lval_callback_0, 0, accum_half_pair.first);
                        this->data[1] = ::insert(this->data[1], idx_lval_callback_1, 0, accum_half_pair.first);
                        this->data[0] = ::insert(this->data[0], idx_lval_callback_0, 1, accum_half_pair.second);
                        this->data[1] = ::insert(this->data[1], idx_lval_callback_1, 1, accum_half_pair.second);
                        idx_lval_callback_0++;
                        idx_lval_callback_1++;
                    } else {
                        UNREACHABLE_MSG("Callback with accum half pair not supported for single block MMAC");
                    }
                } else if constexpr(is_callback_with_accum_pair) {
                    if constexpr (num_blocks == 2) {
                        auto accum_0 = accum_type(this->data[0][idx_rval_callback_0++]);
                        auto accum_1 = accum_type(this->data[1][idx_rval_callback_1++]);
                        callbacks.pre(std::make_pair(accum_0, accum_1));
                    } else {
                        UNREACHABLE_MSG("Callback with accum pair not supported for single block MMAC");
                    }
                }
            }
        };

        auto user_callback = [&](auto idx) __aie_inline {

            // Define aliases for constexpr checks
            constexpr bool is_callback_with_index = std::is_invocable_r_v<void, decltype(callbacks.post), accum_type, decltype(idx)>;
            constexpr bool is_callback_without_index = std::is_invocable_r_v<void, decltype(callbacks.post), accum_type>;
            constexpr bool is_callback_with_accum_pair = std::is_invocable_r_v<void, decltype(callbacks.post), std::pair<accum_type, accum_type>>;
            constexpr bool is_callback_return_accum = std::is_invocable_r_v<accum_type, decltype(callbacks.post), accum_type>;

            constexpr bool is_callback_with_accum_pair_with_index_return_accum_half_pair = std::is_invocable_r_v<std::pair<accum_type_half, accum_type_half>, decltype(callbacks.post), std::pair<accum_type, accum_type>, decltype(idx)>;
            constexpr bool is_callback_with_accum_pair_with_index = std::is_invocable_r_v<void, decltype(callbacks.post), std::pair<accum_type, accum_type>, decltype(idx)>;

            if (pipelined_logic_check(opts.invoke_callback)) {
                if constexpr (num_blocks == 2) {
                    auto accum_0 = accum_type(this->data[0][idx_rval_callback_0++]);
                    auto accum_1 = accum_type(this->data[1][idx_rval_callback_1++]);

                    // Call the user provided callback function
                    if constexpr (is_callback_with_accum_pair_with_index_return_accum_half_pair) {
                        auto accum_half_pair = callbacks.post(std::make_pair(accum_0, accum_1), idx);

                        this->data[0] = ::insert(this->data[0], idx_lval_callback_0, 0, accum_half_pair.first);
                        this->data[1] = ::insert(this->data[1], idx_lval_callback_1, 0, accum_half_pair.first);
                        this->data[0] = ::insert(this->data[0], idx_lval_callback_0, 1, accum_half_pair.second);
                        this->data[1] = ::insert(this->data[1], idx_lval_callback_1, 1, accum_half_pair.second);

                        idx_lval_callback_0++;
                        idx_lval_callback_1++;
                    } else if constexpr (is_callback_return_accum) {
                        this->data[0][idx_lval_callback_0++] = chess_duplicate(callbacks.post(accum_0));
                        this->data[1][idx_lval_callback_1++] = chess_duplicate(callbacks.post(accum_1));
                    } else if constexpr (is_callback_with_index) {
                        callbacks.post(accum_0, idx*2);
                        callbacks.post(accum_1, idx*2+1);
                    } else if constexpr (is_callback_without_index) {
                        callbacks.post(accum_0);
                        callbacks.post(accum_1);
                    } else if constexpr (is_callback_with_accum_pair_with_index) {
                        callbacks.post(std::make_pair(accum_0, accum_1), idx);
                    } else if constexpr (is_callback_with_accum_pair) {
                        callbacks.post(std::make_pair(accum_0, accum_1));
                    }
                } else {
                    auto accum_0 = accum_type(this->data[0][idx_rval_callback_0++]);

                    // Call the user provided callback function
                    if constexpr (is_callback_return_accum) {
                        this->data[0][idx_lval_callback_0++] = chess_duplicate(callbacks.post(accum_0));
                    } else if constexpr (is_callback_with_index) {
                        callbacks.post(accum_0, idx);
                    } else if constexpr (is_callback_without_index) {
                        callbacks.post(accum_0);
                    } else if constexpr (is_callback_with_accum_pair) {
                        UNREACHABLE_MSG("Callback with accum pair not supported for single block MMAC");
                    }
                }
            }
        };

        if (pipelined_logic_check(opts.commit_b)) {
            staging_to_matrix<TypeB>::run();
        }

        if (pipelined_logic_check(opts.callback_conf == aie::mmac_callback_conf::one_per_two_ops)) {
            if (pipelined_logic_check(opts.invoke_callback && opts.invoke_pre_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 4, .peel_back = 0}, aie::loop_options{.peel_front = 2, .peel_back = 2}, aie::loop_options{.peel_front = 0, .peel_back = 4}>(NumRows/num_blocks/2, user_pre_callback, mac_w_prefetch_func_double, user_callback);
            } else if (pipelined_logic_check(opts.invoke_pre_callback)) {

#if __AIE_API_MXINT_SUPPORT__
                if constexpr (utils::is_one_of_v<TypeB, mxint8_ebs8, mxint8_ebs16, mxint8_ebs32>) {
                    aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 1}, aie::loop_options{.peel_front = 0, .peel_back = 3}>(NumRows/num_blocks/2, user_pre_callback, mac_w_prefetch_func_double);
                } else
#endif
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 2}>(NumRows/num_blocks/2, user_pre_callback, mac_w_prefetch_func_double);
            } else if (pipelined_logic_check(opts.invoke_callback)) {

#if __AIE_API_MXINT_SUPPORT__
                if constexpr (utils::is_one_of_v<TypeB, mxint8_ebs8, mxint8_ebs16, mxint8_ebs32>) {
                    aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 1}, aie::loop_options{.peel_front = 0, .peel_back = 3}>(NumRows/num_blocks/2, mac_w_prefetch_func_double, user_callback);
                } else
#endif
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 2}>(NumRows/num_blocks/2, mac_w_prefetch_func_double, user_callback);
            } else /* no callback */ {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 1}, aie::loop_options{.peel_front = 1, .peel_back = 2}>(NumRows/num_blocks, mac_func, w_prefetch_func);
            }
        } else {
            if (pipelined_logic_check(opts.invoke_callback && opts.invoke_pre_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 4, .peel_back = 0}, aie::loop_options{.peel_front = 2, .peel_back = 2}, aie::loop_options{.peel_front = 0, .peel_back = 4}>(NumRows/num_blocks, user_pre_callback, mac_w_prefetch_func, user_callback);
            } else if (pipelined_logic_check(opts.invoke_pre_callback)) {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 2}>(NumRows/num_blocks, user_pre_callback, mac_w_prefetch_func);
            } else if (pipelined_logic_check(opts.invoke_callback)) {
#if __AIE_API_MXINT_SUPPORT__
                if constexpr (utils::is_one_of_v<TypeB, mxint8_ebs8, mxint8_ebs16, mxint8_ebs32>) {
                    aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 1}, aie::loop_options{.peel_front = 0, .peel_back = 3}>(NumRows/num_blocks, mac_w_prefetch_func, user_callback);
                } else
#endif
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 0}, aie::loop_options{.peel_front = 0, .peel_back = 2}>(NumRows/num_blocks, mac_w_prefetch_func, user_callback);
            } else /* no callback */ {
                aie::pipelined_loops<8, aie::loop_options{.peel_front = 2, .peel_back = 1}, aie::loop_options{.peel_front = 1, .peel_back = 2}>(NumRows/num_blocks, mac_func, w_prefetch_func);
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

}
#endif
