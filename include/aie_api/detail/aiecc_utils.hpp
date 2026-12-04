// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#ifndef __AIE_API_DETAIL_AIECC_UTILS_H__
#define __AIE_API_DETAIL_AIECC_UTILS_H__

#if defined(__chess__)
#define AIE_LOOP_UNROLL(x) [[chess::unroll_loop(x)]]
#define AIE_LOOP_UNROLL_FULL [[chess::unroll_loop()]]
#define AIE_LOOP_NO_UNROLL [[chess::no_unroll]]
#define AIE_LOOP_MIN_ITERATION_COUNT(x) [[chess::min_loop_count(x)]]
#define AIE_LOOP_MAX_ITERATION_COUNT(x) [[chess::max_loop_count(x)]]
#define AIE_LOOP_RANGE(a,...) [[chess::min_loop_count(a)]]__VA_OPT__([[chess::max_loop_count(__VA_ARGS__)]])
#define AIE_PREPARE_FOR_PIPELINING [[chess::prepare_for_pipelining]]
#define AIE_NO_PREPARE_FOR_PIPELINING [[chess::no_prepare_for_pipelining]]
#define AIE_MODULO_SCHEDULING_BUDGET_RATIO(x)  [[chess::modulo_scheduling_budget_ratio(x)]]
#define AIE_KEEP_SW_LOOP [[chess::keep_sw_loop]]
#define AIE_PEEL_PIPELINED_LOOP(x)  [[chess::peel_pipelined_loop(x)]]
#define AIE_KEEP_FREE_FOR_PIPELINING(x)  [[chess::keep_free_for_pipelining(x)]]
#define AIE_PIPELINE_ADJUST_PREAMBLE(x) [[chess::pipeline_adjust_preamble(x)]]
#define AIE_ALLOCATE(x)  [[chess::allocate(x)]]
#define AIE_NO_HW_LOOP [[chess::no_hw_loop]]
#define AIE_TRY_INITIATION_INTERVAL(x)
#define AIE_PREPARE_FOR_POSTPIPELINING
#define AIE_PREPARE_FOR_OUTERLOOP_PIPELINING
#define AIE_ENABLE_LEAN_STAGE0_OUTERLOOP_PIPELINING
#define AIE_LOOP_HINT(key, value)
#define AIE_PROPAGATE_RESTRICT

#elif defined(__AIECC__)
#ifndef __STRINGIFY
  #define __STRINGIFY(a) #a
#endif
#define AIE_LOOP_UNROLL(x) _Pragma(__STRINGIFY(clang loop unroll_count(x)))
#define AIE_LOOP_UNROLL_FULL _Pragma("clang loop unroll(full)")
#define AIE_LOOP_NO_UNROLL _Pragma("clang loop unroll(disable)")
#define AIE_LOOP_MIN_ITERATION_COUNT(x) _Pragma(__STRINGIFY(clang loop min_iteration_count(x)))
#define AIE_LOOP_MAX_ITERATION_COUNT(x) _Pragma(__STRINGIFY(clang loop max_iteration_count(x)))
#define AIE_LOOP_RANGE(a,...) AIE_LOOP_MIN_ITERATION_COUNT(a)__VA_OPT__(AIE_LOOP_MAX_ITERATION_COUNT(__VA_ARGS__))
#define AIE_PREPARE_FOR_PIPELINING
#define AIE_NO_PREPARE_FOR_PIPELINING
#define AIE_MODULO_SCHEDULING_BUDGET_RATIO(x)
#define AIE_KEEP_SW_LOOP
#define AIE_PEEL_PIPELINED_LOOP(x)
#define AIE_KEEP_FREE_FOR_PIPELINING(x)
#define AIE_PIPELINE_ADJUST_PREAMBLE(x)
#define AIE_ALLOCATE(x)
#define AIE_NO_HW_LOOP
#define AIE_TRY_INITIATION_INTERVAL(x) _Pragma(__STRINGIFY(clang loop pipeline_initiation_interval(x)))
#define AIE_PREPARE_FOR_POSTPIPELINING _Pragma("clang loop pipeline(disable)")
#define AIE_PREPARE_FOR_OUTERLOOP_PIPELINING _Pragma("clang loop hint(aie-enable-outer-loop-pipelining, true)")
#define AIE_ENABLE_LEAN_STAGE0_OUTERLOOP_PIPELINING _Pragma("clang loop hint(aie-outer-loop-pipelining-lean-stage0, true)")
#define AIE_LOOP_HINT(key, value) _Pragma(__STRINGIFY(clang loop hint(key, value)))
#define AIE_PROPAGATE_RESTRICT __attribute__((aie_propagate_restrict))

#else
#define AIE_LOOP_UNROLL(x)
#define AIE_LOOP_UNROLL_FULL
#define AIE_LOOP_NO_UNROLL
#define AIE_LOOP_MIN_ITERATION_COUNT(x)
#define AIE_LOOP_MAX_ITERATION_COUNT(x)
#define AIE_LOOP_RANGE(a,...)
#define AIE_PREPARE_FOR_PIPELINING
#define AIE_NO_PREPARE_FOR_PIPELINING
#define AIE_MODULO_SCHEDULING_BUDGET_RATIO(x)
#define AIE_KEEP_SW_LOOP
#define AIE_PEEL_PIPELINED_LOOP(x)
#define AIE_KEEP_FREE_FOR_PIPELINING(x)
#define AIE_PIPELINE_ADJUST_PREAMBLE(x)
#define AIE_ALLOCATE(x)
#define AIE_NO_HW_LOOP
#define AIE_TRY_INITIATION_INTERVAL(x)
#define AIE_PREPARE_FOR_POSTPIPELINING
#define AIE_PREPARE_FOR_OUTERLOOP_PIPELINING
#define AIE_ENABLE_LEAN_STAGE0_OUTERLOOP_PIPELINING
#define AIE_LOOP_HINT(key, value)
#define AIE_PROPAGATE_RESTRICT
#endif

// Available for all compilers: AIE_LOOP_RANGE is defined in each branch above.
// Loop versioning: splits a loop into two versions based on runtime count.
// High-count branch gets AIE_LOOP_RANGE(MinIters,) for aggressive pipelining;
// low-count branch gets AIE_LOOP_RANGE(1,).
// body: a callable (lambda) to execute per iteration.
// Optional trailing args: pragma macros placed before each for loop
//   (e.g., AIE_LOOP_NO_UNROLL). Multiple pragmas should be space-separated.
// Note: define body as a named lambda before invoking to avoid preprocessor
//   issues with commas in template arguments.
#define VERSIONED_LOOP(MinIters, count, body, ...) \
    do { \
        if ((count) >= (MinIters)) { \
            __VA_ARGS__ \
            AIE_PREPARE_FOR_PIPELINING \
            AIE_LOOP_RANGE(MinIters,) \
            for (int _vl_i = 0; _vl_i < (count); _vl_i++) { (body)(); } \
        } else { \
            AIE_NO_PREPARE_FOR_PIPELINING \
            AIE_LOOP_RANGE(1,) \
            AIE_LOOP_NO_UNROLL \
            for (int _vl_i = 0; _vl_i < (count); _vl_i++) { (body)(); } \
        } \
    } while(0)

#endif // __AIE_API_DETAIL_AIECC_UTILS_H__
