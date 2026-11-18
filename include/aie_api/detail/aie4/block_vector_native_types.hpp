// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE4_BLOCK_VECTOR_NATIVE_TYPES__HPP__
#define __AIE_API_DETAIL_AIE4_BLOCK_VECTOR_NATIVE_TYPES__HPP__

#include "../accum.hpp"

namespace aie::detail {

template <typename T> struct block_vector_fill_frequency;

template <unsigned Elems, typename NativeStorage>
struct compound_block_vector_storage
{
    static_assert(utils::is_powerof2(Elems), "Vector sizes are required to be powers of two");

    static constexpr unsigned native_elems = native_vector_traits<typename NativeStorage::type>::size;
    static constexpr unsigned N = Elems / native_elems;
    using native_type = typename NativeStorage::type;

    using type = std::array<native_type, N>;
    static type undef() { return utils::make_array<N>(NativeStorage::undef); }

    using pointer_type = typename NativeStorage::pointer_type;
};

template <typename T, unsigned Elems> struct block_vector_set;

template <unsigned Elems, typename T> static auto vector_extract(const T &v, unsigned idx);

template <typename T> struct native_vector_traits;

#if __AIE_ARCH__ == 40

template <> struct is_valid_block_type<mx6 > : std::true_type {};
template <> struct is_valid_block_type<mx6b> : std::true_type {};

template <typename T>
struct native_block_vector_length
{
    static constexpr unsigned value = 256;
};

template <> struct block_vector_fill_frequency<mx6 > { static constexpr unsigned value = 2; };
template <> struct block_vector_fill_frequency<mx6b> { static constexpr unsigned value = 2; };


template <> struct block_vector_storage<mx6,   32> { using type =  v32mx6;   static type undef() { return ::undef_v32mx6();    } using pointer_type =  v32mx6_unaligned;  };
template <> struct block_vector_storage<mx6,   64> { using type =  v64mx6;   static type undef() { return ::undef_v64mx6();    } using pointer_type =  v64mx6_unaligned;  };
template <> struct block_vector_storage<mx6,  128> { using type = v128mx6;   static type undef() { return ::undef_v128mx6();   } using pointer_type = v128mx6_unaligned;  };
template <> struct block_vector_storage<mx6,  256> { using type = v256mx6;   static type undef() { return ::undef_v256mx6();   } using pointer_type = v256mx6_unaligned;  };

template <> struct block_vector_storage<mx6b,  32> { using type =  v32mx6b;  static type undef() { return ::undef_v32mx6b();   } using pointer_type =  v32mx6b_unaligned; };
template <> struct block_vector_storage<mx6b,  64> { using type =  v64mx6b;  static type undef() { return ::undef_v64mx6b();   } using pointer_type =  v64mx6b_unaligned; };
template <> struct block_vector_storage<mx6b, 128> { using type = v128mx6b;  static type undef() { return ::undef_v128mx6b();  } using pointer_type = v128mx6b_unaligned; };
template <> struct block_vector_storage<mx6b, 256> { using type = v256mx6b;  static type undef() { return ::undef_v256mx6b();  } using pointer_type = v256mx6b_unaligned; };

template <unsigned N> requires (N >= 512) struct block_vector_storage<mx6,  N> : compound_block_vector_storage<N, block_vector_storage<mx6,  256>> {};
template <unsigned N> requires (N >= 512) struct block_vector_storage<mx6b, N> : compound_block_vector_storage<N, block_vector_storage<mx6b, 256>> {};


template <>               struct native_block_vector_type<mx6,     32> { using type =  v32mx6;  };
template <>               struct native_block_vector_type<mx6,     64> { using type =  v64mx6;  };
template <>               struct native_block_vector_type<mx6,    128> { using type = v128mx6;  };
template <unsigned Elems> struct native_block_vector_type<mx6,  Elems> { using type = v256mx6;  };

template <>               struct native_block_vector_type<mx6b,    32> { using type =  v32mx6b; };
template <>               struct native_block_vector_type<mx6b,    64> { using type =  v64mx6b; };
template <>               struct native_block_vector_type<mx6b,   128> { using type = v128mx6b; };
template <unsigned Elems> struct native_block_vector_type<mx6b, Elems> { using type = v256mx6b; };


template <> struct block_vector_set<mx6,  128> { static v128mx6   run(const v64mx6   &v, unsigned idx) { return ::set_v128mx6(idx, v);  } };
template <> struct block_vector_set<mx6,  256> { static v256mx6   run(const v64mx6   &v, unsigned idx) { return ::set_v256mx6(idx, v);  }
                                                 static v256mx6   run(const v128mx6  &v, unsigned idx) { return ::set_v256mx6(idx, v);  } };

template <> struct block_vector_set<mx6b, 128> { static v128mx6b  run(const v64mx6b  &v, unsigned idx) { return ::set_v128mx6b(idx, v); } };
template <> struct block_vector_set<mx6b, 256> { static v256mx6b  run(const v64mx6b  &v, unsigned idx) { return ::set_v256mx6b(idx, v); }
                                                 static v256mx6b  run(const v128mx6b &v, unsigned idx) { return ::set_v256mx6b(idx, v); } };


template <> inline auto vector_extract< 64,  v128mx6> (const v128mx6  &v, unsigned idx) { return ::extract_v64mx6 (v, idx);                                   };
template <> inline auto vector_extract< 64,  v256mx6> (const v256mx6  &v, unsigned idx) { return ::extract_v64mx6 (::extract_v128mx6(v, idx / 2), idx % 2);   };
template <> inline auto vector_extract<128,  v256mx6> (const v256mx6  &v, unsigned idx) { return ::extract_v128mx6(v, idx);                                   };

template <> inline auto vector_extract< 64, v128mx6b> (const v128mx6b &v, unsigned idx) { return ::extract_v64mx6b (v, idx);                                  };
template <> inline auto vector_extract< 64, v256mx6b> (const v256mx6b &v, unsigned idx) { return ::extract_v64mx6b (::extract_v128mx6b(v, idx / 2), idx % 2); };
template <> inline auto vector_extract<128, v256mx6b> (const v256mx6b &v, unsigned idx) { return ::extract_v128mx6b(v, idx);                                  };


template <> struct native_vector_traits<  v64mx6> { using value_type = mx6;   static constexpr unsigned size =  64; };
template <> struct native_vector_traits< v128mx6> { using value_type = mx6;   static constexpr unsigned size = 128; };
template <> struct native_vector_traits< v256mx6> { using value_type = mx6;   static constexpr unsigned size = 256; };

template <> struct native_vector_traits< v64mx6b> { using value_type = mx6b;  static constexpr unsigned size =  64; };
template <> struct native_vector_traits<v128mx6b> { using value_type = mx6b;  static constexpr unsigned size = 128; };
template <> struct native_vector_traits<v256mx6b> { using value_type = mx6b;  static constexpr unsigned size = 256; };

template <> struct type_bits<mx6 > { static constexpr unsigned value = 5; };
template <> struct type_bits<mx6b> { static constexpr unsigned value = 5; };

#elif __AIE_ARCH__ == 42

template <> struct is_valid_block_type<mxfp4>        : std::true_type {};
template <> struct is_valid_block_type<mxfp6>        : std::true_type {};
template <> struct is_valid_block_type<mxfp8>        : std::true_type {};
template <> struct is_valid_block_type<mxint8_ebs8>  : std::true_type {};
template <> struct is_valid_block_type<mxint8_ebs16> : std::true_type {};
template <> struct is_valid_block_type<mxint8_ebs32> : std::true_type {};

template <typename T>
struct native_block_vector_length
{
    static constexpr unsigned value = 128;
};

template <> struct block_vector_fill_frequency<mxfp4>        { static constexpr unsigned value =  0; };
template <> struct block_vector_fill_frequency<mxfp6>        { static constexpr unsigned value =  0; };
template <> struct block_vector_fill_frequency<mxfp8>        { static constexpr unsigned value = 32; };
template <> struct block_vector_fill_frequency<mxint8_ebs8>  { static constexpr unsigned value =  8; };
template <> struct block_vector_fill_frequency<mxint8_ebs16> { static constexpr unsigned value = 16; };
template <> struct block_vector_fill_frequency<mxint8_ebs32> { static constexpr unsigned value = 32; };


template <> struct block_vector_storage<mxfp4,   32> { using type =  v32mxfp8;   static type undef() { return ::undef_v32mxfp8();    } using pointer_type =  v32mxfp4_unaligned;  };
template <> struct block_vector_storage<mxfp4,   64> { using type =  v64mxfp8;   static type undef() { return ::undef_v64mxfp8();    } using pointer_type =  v64mxfp4_unaligned;  };
template <> struct block_vector_storage<mxfp4,  128> { using type = v128mxfp8;   static type undef() { return ::undef_v128mxfp8();   } using pointer_type = v128mxfp4_unaligned;  };

template <> struct block_vector_storage<mxfp6,   32> { using type =  v32mxfp8;   static type undef() { return ::undef_v32mxfp8();    } using pointer_type =  v32mxfp6_unaligned;  };
template <> struct block_vector_storage<mxfp6,   64> { using type =  v64mxfp8;   static type undef() { return ::undef_v64mxfp8();    } using pointer_type =  v64mxfp6_unaligned;  };
template <> struct block_vector_storage<mxfp6,  128> { using type = v128mxfp8;   static type undef() { return ::undef_v128mxfp8();   } using pointer_type = v128mxfp6_unaligned;  };

template <> struct block_vector_storage<mxfp8,   32> { using type =  v32mxfp8;   static type undef() { return ::undef_v32mxfp8();    } using pointer_type =  v32mxfp8_unaligned;  };
template <> struct block_vector_storage<mxfp8,   64> { using type =  v64mxfp8;   static type undef() { return ::undef_v64mxfp8();    } using pointer_type =  v64mxfp8_unaligned;  };
template <> struct block_vector_storage<mxfp8,  128> { using type = v128mxfp8;   static type undef() { return ::undef_v128mxfp8();   } using pointer_type = v128mxfp8_unaligned;  };

template <> struct block_vector_storage<mxint8_ebs8,    32> { using type =   v32mxint8_ebs8;   static type undef() { return ::undef_v32mxint8_ebs8();     } using pointer_type =  v32mxint8_ebs8_unaligned;   };
template <> struct block_vector_storage<mxint8_ebs8,    64> { using type =   v64mxint8_ebs8;   static type undef() { return ::undef_v64mxint8_ebs8();     } using pointer_type =  v64mxint8_ebs8_unaligned;   };
template <> struct block_vector_storage<mxint8_ebs8,   128> { using type =  v128mxint8_ebs8;   static type undef() { return ::undef_v128mxint8_ebs8();    } using pointer_type = v128mxint8_ebs8_unaligned;   };

template <> struct block_vector_storage<mxint8_ebs16,   32> { using type =  v32mxint8_ebs16;   static type undef() { return ::undef_v32mxint8_ebs16();    } using pointer_type =  v32mxint8_ebs16_unaligned;  };
template <> struct block_vector_storage<mxint8_ebs16,   64> { using type =  v64mxint8_ebs16;   static type undef() { return ::undef_v64mxint8_ebs16();    } using pointer_type =  v64mxint8_ebs16_unaligned;  };
template <> struct block_vector_storage<mxint8_ebs16,  128> { using type = v128mxint8_ebs16;   static type undef() { return ::undef_v128mxint8_ebs16();   } using pointer_type = v128mxint8_ebs16_unaligned;  };

template <> struct block_vector_storage<mxint8_ebs32,   32> { using type =  v32mxint8_ebs32;   static type undef() { return ::undef_v32mxint8_ebs32();    } using pointer_type =  v32mxint8_ebs32_unaligned;  };
template <> struct block_vector_storage<mxint8_ebs32,   64> { using type =  v64mxint8_ebs32;   static type undef() { return ::undef_v64mxint8_ebs32();    } using pointer_type =  v64mxint8_ebs32_unaligned;  };
template <> struct block_vector_storage<mxint8_ebs32,  128> { using type = v128mxint8_ebs32;   static type undef() { return ::undef_v128mxint8_ebs32();   } using pointer_type = v128mxint8_ebs32_unaligned;  };

template <unsigned N> requires (N >= 256) struct block_vector_storage<mxfp4,        N> : compound_block_vector_storage<N, block_vector_storage<mxfp4,        128>> {};
template <unsigned N> requires (N >= 256) struct block_vector_storage<mxfp6,        N> : compound_block_vector_storage<N, block_vector_storage<mxfp6,        128>> {};
template <unsigned N> requires (N >= 256) struct block_vector_storage<mxfp8,        N> : compound_block_vector_storage<N, block_vector_storage<mxfp8,        128>> {};
template <unsigned N> requires (N >= 256) struct block_vector_storage<mxint8_ebs8,  N> : compound_block_vector_storage<N, block_vector_storage<mxint8_ebs8,  128>> {};
template <unsigned N> requires (N >= 256) struct block_vector_storage<mxint8_ebs16, N> : compound_block_vector_storage<N, block_vector_storage<mxint8_ebs16, 128>> {};
template <unsigned N> requires (N >= 256) struct block_vector_storage<mxint8_ebs32, N> : compound_block_vector_storage<N, block_vector_storage<mxint8_ebs32, 128>> {};


template <>               struct native_block_vector_type<mxfp4,     32> { using type =  v32mxfp4;  };
template <>               struct native_block_vector_type<mxfp4,     64> { using type =  v64mxfp4;  };
template <unsigned Elems> struct native_block_vector_type<mxfp4,  Elems> { using type = v128mxfp4;  };

template <>               struct native_block_vector_type<mxfp6,     32> { using type =  v32mxfp6;  };
template <>               struct native_block_vector_type<mxfp6,     64> { using type =  v64mxfp6;  };
template <unsigned Elems> struct native_block_vector_type<mxfp6,  Elems> { using type = v128mxfp6;  };

template <>               struct native_block_vector_type<mxfp8,     32> { using type =  v32mxfp8;  };
template <>               struct native_block_vector_type<mxfp8,     64> { using type =  v64mxfp8;  };
template <unsigned Elems> struct native_block_vector_type<mxfp8,  Elems> { using type = v128mxfp8;  };

template <>               struct native_block_vector_type<mxint8_ebs8,      32> { using type =   v32mxint8_ebs8;  };
template <>               struct native_block_vector_type<mxint8_ebs8,      64> { using type =   v64mxint8_ebs8;  };
template <unsigned Elems> struct native_block_vector_type<mxint8_ebs8,   Elems> { using type =  v128mxint8_ebs8;  };

template <>               struct native_block_vector_type<mxint8_ebs16,     32> { using type =  v32mxint8_ebs16;  };
template <>               struct native_block_vector_type<mxint8_ebs16,     64> { using type =  v64mxint8_ebs16;  };
template <unsigned Elems> struct native_block_vector_type<mxint8_ebs16,  Elems> { using type = v128mxint8_ebs16;  };

template <>               struct native_block_vector_type<mxint8_ebs32,     32> { using type =  v32mxint8_ebs32;  };
template <>               struct native_block_vector_type<mxint8_ebs32,     64> { using type =  v64mxint8_ebs32;  };
template <unsigned Elems> struct native_block_vector_type<mxint8_ebs32,  Elems> { using type = v128mxint8_ebs32;  };


template <> struct block_vector_set<mxfp4,   64> { static v64mxfp4    run(const v32mxfp4   &v, unsigned idx) { return ::set_v64mxfp4(idx, v);   } };
template <> struct block_vector_set<mxfp4,  128> { static v128mxfp4   run(const v32mxfp4   &v, unsigned idx) { return ::set_v128mxfp4(idx, v);  }
                                                   static v128mxfp4   run(const v64mxfp4   &v, unsigned idx) { return ::set_v128mxfp4(idx, v);  } };

template <> struct block_vector_set<mxfp6,   64> { static v64mxfp6    run(const v32mxfp6   &v, unsigned idx) { return ::set_v64mxfp6(idx, v);   } };
template <> struct block_vector_set<mxfp6,  128> { static v128mxfp6   run(const v32mxfp6   &v, unsigned idx) { return ::set_v128mxfp6(idx, v);  }
                                                   static v128mxfp6   run(const v64mxfp6   &v, unsigned idx) { return ::set_v128mxfp6(idx, v);  } };

template <> struct block_vector_set<mxfp8,   64> { static v64mxfp8    run(const v32mxfp8   &v, unsigned idx) { return ::set_v64mxfp8(idx, v);   } };
template <> struct block_vector_set<mxfp8,  128> { static v128mxfp8   run(const v32mxfp8   &v, unsigned idx) { return ::set_v128mxfp8(idx, v);  }
                                                   static v128mxfp8   run(const v64mxfp8   &v, unsigned idx) { return ::set_v128mxfp8(idx, v);  } };

template <> struct block_vector_set<mxint8_ebs8,    64> { static v64mxint8_ebs8     run(const v32mxint8_ebs8    &v, unsigned idx) { return ::set_v64mxint8_ebs8(idx, v);    } };
template <> struct block_vector_set<mxint8_ebs8,   128> { static v128mxint8_ebs8    run(const v32mxint8_ebs8    &v, unsigned idx) { return ::set_v128mxint8_ebs8(idx, v);   }
                                                          static v128mxint8_ebs8    run(const v64mxint8_ebs8    &v, unsigned idx) { return ::set_v128mxint8_ebs8(idx, v);   } };

template <> struct block_vector_set<mxint8_ebs16,   64> { static v64mxint8_ebs16    run(const v32mxint8_ebs16   &v, unsigned idx) { return ::set_v64mxint8_ebs16(idx, v);   } };
template <> struct block_vector_set<mxint8_ebs16,  128> { static v128mxint8_ebs16   run(const v32mxint8_ebs16   &v, unsigned idx) { return ::set_v128mxint8_ebs16(idx, v);  }
                                                          static v128mxint8_ebs16   run(const v64mxint8_ebs16   &v, unsigned idx) { return ::set_v128mxint8_ebs16(idx, v);  } };

template <> struct block_vector_set<mxint8_ebs32,   64> { static v64mxint8_ebs32    run(const v32mxint8_ebs32   &v, unsigned idx) { return ::set_v64mxint8_ebs32(idx, v);   } };
template <> struct block_vector_set<mxint8_ebs32,  128> { static v128mxint8_ebs32   run(const v32mxint8_ebs32   &v, unsigned idx) { return ::set_v128mxint8_ebs32(idx, v);  }
                                                          static v128mxint8_ebs32   run(const v64mxint8_ebs32   &v, unsigned idx) { return ::set_v128mxint8_ebs32(idx, v);  } };

template <> inline auto vector_extract< 64, v128mxfp4>        (const v128mxfp4         &v, unsigned idx) { return ::extract_v64mxfp4        (v, idx); };
template <> inline auto vector_extract< 64, v128mxfp6>        (const v128mxfp6         &v, unsigned idx) { return ::extract_v64mxfp6        (v, idx); };
template <> inline auto vector_extract< 64, v128mxfp8>        (const v128mxfp8         &v, unsigned idx) { return ::extract_v64mxfp8        (v, idx); };
template <> inline auto vector_extract< 64, v128mxint8_ebs8>  (const v128mxint8_ebs8   &v, unsigned idx) { return ::extract_v64mxint8_ebs8  (v, idx); };
template <> inline auto vector_extract< 64, v128mxint8_ebs16> (const v128mxint8_ebs16  &v, unsigned idx) { return ::extract_v64mxint8_ebs16 (v, idx); };
template <> inline auto vector_extract< 64, v128mxint8_ebs32> (const v128mxint8_ebs32  &v, unsigned idx) { return ::extract_v64mxint8_ebs32 (v, idx); };


template <> struct native_vector_traits<  v32mxfp4> { using value_type = mxfp4;   static constexpr unsigned size =  32; };
template <> struct native_vector_traits<  v64mxfp4> { using value_type = mxfp4;   static constexpr unsigned size =  64; };
template <> struct native_vector_traits< v128mxfp4> { using value_type = mxfp4;   static constexpr unsigned size = 128; };

template <> struct native_vector_traits<  v32mxfp6> { using value_type = mxfp6;   static constexpr unsigned size =  32; };
template <> struct native_vector_traits<  v64mxfp6> { using value_type = mxfp6;   static constexpr unsigned size =  64; };
template <> struct native_vector_traits< v128mxfp6> { using value_type = mxfp6;   static constexpr unsigned size = 128; };

template <> struct native_vector_traits<  v32mxfp8> { using value_type = mxfp8;   static constexpr unsigned size =  32; };
template <> struct native_vector_traits<  v64mxfp8> { using value_type = mxfp8;   static constexpr unsigned size =  64; };
template <> struct native_vector_traits< v128mxfp8> { using value_type = mxfp8;   static constexpr unsigned size = 128; };

template <> struct native_vector_traits<  v32mxint8_ebs8>  { using value_type = mxint8_ebs8;    static constexpr unsigned size =  32; };
template <> struct native_vector_traits<  v64mxint8_ebs8>  { using value_type = mxint8_ebs8;    static constexpr unsigned size =  64; };
template <> struct native_vector_traits< v128mxint8_ebs8>  { using value_type = mxint8_ebs8;    static constexpr unsigned size = 128; };

template <> struct native_vector_traits<  v32mxint8_ebs16> { using value_type = mxint8_ebs16;   static constexpr unsigned size =  32; };
template <> struct native_vector_traits<  v64mxint8_ebs16> { using value_type = mxint8_ebs16;   static constexpr unsigned size =  64; };
template <> struct native_vector_traits< v128mxint8_ebs16> { using value_type = mxint8_ebs16;   static constexpr unsigned size = 128; };

template <> struct native_vector_traits<  v32mxint8_ebs32> { using value_type = mxint8_ebs32;   static constexpr unsigned size =  32; };
template <> struct native_vector_traits<  v64mxint8_ebs32> { using value_type = mxint8_ebs32;   static constexpr unsigned size =  64; };
template <> struct native_vector_traits< v128mxint8_ebs32> { using value_type = mxint8_ebs32;   static constexpr unsigned size = 128; };

template <> struct type_bits<mxfp4>        { static constexpr unsigned value = 4; };
template <> struct type_bits<mxfp6>        { static constexpr unsigned value = 6; };
template <> struct type_bits<mxfp8>        { static constexpr unsigned value = 8; };
template <> struct type_bits<mxint8_ebs8 > { static constexpr unsigned value = 8; };
template <> struct type_bits<mxint8_ebs16> { static constexpr unsigned value = 8; };
template <> struct type_bits<mxint8_ebs32> { static constexpr unsigned value = 8; };

#endif


template <typename T>
static constexpr unsigned block_vector_fill_frequency_v = block_vector_fill_frequency<T>::value;

template <typename T, unsigned Elems>
using native_block_vector_type_t = typename native_block_vector_type<T, Elems>::type;


} // namespace aie::detail

#endif // __AIE_API_DETAIL_AIE2PS_BLOCK_VECTOR_NATIVE_TYPES__HPP__

