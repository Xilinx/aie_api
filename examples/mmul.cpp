// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#include <aie_api/aie.hpp>

//![Blocked matrix multiplication]
template <unsigned M, unsigned K, unsigned N>
void mmul_blocked(unsigned rowA, unsigned colA, unsigned colB,
                  const int16 * __restrict pA, const int16 * __restrict pB, int16 * __restrict pC)
{
   using MMUL = aie::mmul<M, K, N, int16, int16>;

   for (unsigned z = 0; z < rowA / M; z += 2) chess_loop_range(2,) {
       int16 * __restrict pC1 = pC + (      z * colB +       0) * MMUL::size_C;
       int16 * __restrict pC2 = pC + ((z + 1) * colB +       0) * MMUL::size_C;

       for (unsigned j = 0; j < colB / N; j += 2) chess_loop_range(2,) {
           const int16 * __restrict pA1 = pA + (      z * colA +       0) * MMUL::size_A;
           const int16 * __restrict pA2 = pA + ((z + 1) * colA +       0) * MMUL::size_A;
           const int16 * __restrict pB1 = pB + (      0 * colB +       j) * MMUL::size_B;
           const int16 * __restrict pB2 = pB + (      0 * colB + (j + 1)) * MMUL::size_B;

           aie::vector<int16, MMUL::size_A> A0 = aie::load_v<MMUL::size_A>(pA1); pA1 += MMUL::size_A;
           aie::vector<int16, MMUL::size_A> A1 = aie::load_v<MMUL::size_A>(pA2); pA2 += MMUL::size_A;
           aie::vector<int16, MMUL::size_B> B0 = aie::load_v<MMUL::size_B>(pB1); pB1 += MMUL::size_B * colB;
           aie::vector<int16, MMUL::size_B> B1 = aie::load_v<MMUL::size_B>(pB2); pB2 += MMUL::size_B * colB;

           MMUL C00; C00.mul(A0, B0);
           MMUL C01; C01.mul(A0, B1);
           MMUL C10; C10.mul(A1, B0);
           MMUL C11; C11.mul(A1, B1);

           for (unsigned i = 1; i < colA / K; ++i) chess_prepare_for_pipelining chess_loop_range(3,) {
               A0 = aie::load_v<MMUL::size_A>(pA1); pA1 += MMUL::size_A;
               A1 = aie::load_v<MMUL::size_A>(pA2); pA2 += MMUL::size_A;
               B0 = aie::load_v<MMUL::size_B>(pB1); pB1 += MMUL::size_B * colB;
               B1 = aie::load_v<MMUL::size_B>(pB2); pB2 += MMUL::size_B * colB;

               C00.mac(A0, B0);
               C01.mac(A0, B1);
               C10.mac(A1, B0);
               C11.mac(A1, B1);
           }

           aie::store_v(pC1, C00.template to_vector<int16>()); pC1 += MMUL::size_C;
           aie::store_v(pC1, C01.template to_vector<int16>()); pC1 += MMUL::size_C;
           aie::store_v(pC2, C10.template to_vector<int16>()); pC2 += MMUL::size_C;
           aie::store_v(pC2, C11.template to_vector<int16>()); pC2 += MMUL::size_C;
       }
   }
}
//![Blocked matrix multiplication]

#if __AIE_ARCH__ == 40 || __AIE_ARCH__ == 42
//![MMAC 64x64x64 test]
void test_mmul(int8 * __restrict pa, int8 * __restrict pw, int8 * __restrict po)
{
    using MMUL = aie::mmul<64, 64, 64, int8, int8, accauto>;

    auto weights_desc = aie::make_tensor_descriptor<int8, 128, aie::data_layout::column_major>(
                                                                aie::tensor_dim(64u, 0),
                                                                aie::tensor_dim(32u, 1));
    auto weights = aie::make_tensor_buffer_stream(pw, weights_desc);

    auto activations_desc = aie::make_tensor_descriptor<int8, 64>(aie::tensor_dim(64u, 1));
    auto activations = aie::make_tensor_buffer_stream(pa, activations_desc);

    auto output_desc = aie::make_tensor_descriptor<int8, 64>(aie::tensor_dim(64u, 1));
    auto output = aie::make_tensor_buffer_stream(po, output_desc);

    MMUL mmac;

    mmac.mul(activations, weights, aie::mmac_opts{.load_b=true, .prefetch_b = false});

    for (unsigned i = 0; i < 64; i++) {
        output << mmac.to_accum(i).to_vector<int8>();
    }
}
//![MMAC 64x64x64 test]

//![MMAC 64xKx64 test]
template <unsigned K>
void test_mmul(int8 * __restrict pa, int8 * __restrict pw, int8 * __restrict po)
{
    using MMUL = aie::mmul<64, 64, 64, int8, int8, accauto>;
    using accum_type = typename MMUL::accum_type;

    constexpr unsigned itersK = K / MMUL::K;
    constexpr unsigned itersTotal = itersK;

    auto weights_desc = aie::make_tensor_descriptor<int8, 128, aie::data_layout::column_major>(
                                                                aie::tensor_dim(itersK, 32),
                                                                aie::tensor_dim(32u, 1));
    auto weights = aie::make_tensor_buffer_stream(pw, weights_desc);

    auto activations_desc = aie::make_tensor_descriptor<int8, 64>( aie::tensor_dim(itersK, 1),
                                                                   aie::tensor_dim(64u, itersK));
    auto activations = aie::make_tensor_buffer_stream(pa, activations_desc);

    auto output_desc = aie::make_tensor_descriptor<int8, 64>(aie::tensor_dim(64u, 1));
    auto output = aie::make_tensor_buffer_stream(po, output_desc);

    MMUL mmac;

    aie::pipelined_loop<itersTotal, aie::loop_options{.peel_front = 1, .peel_back = 1}>(itersTotal, [&]( auto i )  __aie_inline
    {
        constexpr bool firstInner = i.first_iter();
        constexpr bool lastInner = i.last_iter();

        auto store_body = [&](accum_type accum)  __aie_inline {
            output << accum.template to_vector<int8>();
        };

        // load b on first iteration and prefetch b except on the last iteration
        // invoke store callback on the last iteration
        constexpr aie::mmac_opts opts {
            .load_b  = firstInner,
            .prefetch_b = !lastInner,
            .invoke_callback = lastInner
        };

        mmac.mac(activations, weights, opts, store_body);
    });
}
//![MMAC 64xKx64 test]
#endif
