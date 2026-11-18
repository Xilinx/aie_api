// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Xilinx, Inc.
// Copyright (C) 2022-2026 Advanced Micro Devices, Inc.

#pragma once

#ifndef __AIE_API_DETAIL_AIE2_VECTOR__HPP__
#define __AIE_API_DETAIL_AIE2_VECTOR__HPP__

#include <algorithm>
#include <ratio>

#include "../ld_st.hpp"

namespace aie::detail {

struct native_vector_bits
{
    static constexpr unsigned value = 512;
};

template <typename T>
struct native_vector_length
{
    static constexpr unsigned value = 512 / type_bits_v<T>;
};

struct max_intrinsic_vector_bits
{
#if __AIE_API_1024B_VECTOR_BACKEND__
    static constexpr unsigned value = 1024;
#else
    static constexpr unsigned value = 512;
#endif
};

template <typename T, unsigned Elems = max_intrinsic_vector_bits::value / type_bits_v<T>>
struct max_intrinsic_vector_elems
{
#if __AIE_API_1024B_VECTOR_BACKEND__
    static constexpr unsigned value = (type_bits_v<T> * Elems <= 512) ? 512 / type_bits_v<T>
                                                                      : max_intrinsic_vector_bits::value / type_bits_v<T>;
#else
    static constexpr unsigned value = max_intrinsic_vector_bits::value / type_bits_v<T>;
#endif
};

template <typename T, unsigned Elems = max_intrinsic_vector_bits::value / type_bits_v<T>>
static constexpr unsigned max_intrinsic_vector_elems_v = max_intrinsic_vector_elems<T, Elems>::value;

template <unsigned Elems, typename T> static auto vector_extract(const T &v, unsigned idx);

template <> inline auto vector_extract<64,  v128int8>(const  v128int8 &v, unsigned idx)  { return ::extract_v64int8(v, idx);   };
template <> inline auto vector_extract<64, v128uint8>(const v128uint8 &v, unsigned idx)  { return ::extract_v64uint8(v, idx);  };
template <> inline auto vector_extract<32,  v128int8>(const  v128int8 &v, unsigned idx)  { return ::extract_v32int8(v, idx);   };
template <> inline auto vector_extract<32, v128uint8>(const v128uint8 &v, unsigned idx)  { return ::extract_v32uint8(v, idx);  };
template <> inline auto vector_extract<32,   v64int8>(const   v64int8 &v, unsigned idx)  { return ::extract_v32int8(v, idx);   };
template <> inline auto vector_extract<32,  v64uint8>(const  v64uint8 &v, unsigned idx)  { return ::extract_v32uint8(v, idx);  };
template <> inline auto vector_extract<16,   v64int8>(const   v64int8 &v, unsigned idx)  { return ::extract_v16int8(v, idx);   };
template <> inline auto vector_extract<16,  v64uint8>(const  v64uint8 &v, unsigned idx)  { return ::extract_v16uint8(v, idx);  };
template <> inline auto vector_extract<16,   v32int8>(const   v32int8 &v, unsigned idx)  { return ::extract_v16int8(v, idx);   };
template <> inline auto vector_extract<16,  v32uint8>(const  v32uint8 &v, unsigned idx)  { return ::extract_v16uint8(v, idx);  };

template <> inline auto vector_extract<32,  v64int16>(const  v64int16 &v, unsigned idx) { return ::extract_v32int16(v, idx);  };
template <> inline auto vector_extract<32, v64uint16>(const v64uint16 &v, unsigned idx) { return ::extract_v32uint16(v, idx); };
template <> inline auto vector_extract<16,  v64int16>(const  v64int16 &v, unsigned idx) { return ::extract_v16int16(v, idx);  };
template <> inline auto vector_extract<16, v64uint16>(const v64uint16 &v, unsigned idx) { return ::extract_v16uint16(v, idx); };
template <> inline auto vector_extract<16,  v32int16>(const  v32int16 &v, unsigned idx) { return ::extract_v16int16(v, idx);  };
template <> inline auto vector_extract<16, v32uint16>(const v32uint16 &v, unsigned idx) { return ::extract_v16uint16(v, idx); };
template <> inline auto vector_extract<8,   v32int16>(const  v32int16 &v, unsigned idx) { return ::extract_v8int16(v, idx);   };
template <> inline auto vector_extract<8,  v32uint16>(const v32uint16 &v, unsigned idx) { return ::extract_v8uint16(v, idx);  };
template <> inline auto vector_extract<8,   v16int16>(const  v16int16 &v, unsigned idx) { return ::extract_v8int16(v, idx);   };
template <> inline auto vector_extract<8,  v16uint16>(const v16uint16 &v, unsigned idx) { return ::extract_v8uint16(v, idx);  };

template <> inline auto vector_extract<16,  v32int32>(const  v32int32 &v, unsigned idx) { return ::extract_v16int32(v, idx);   };
template <> inline auto vector_extract<16, v32uint32>(const v32uint32 &v, unsigned idx) { return ::extract_v16uint32(v, idx);  };
template <> inline auto vector_extract<8,   v32int32>(const  v32int32 &v, unsigned idx) { return ::extract_v8int32(v, idx);    };
template <> inline auto vector_extract<8,  v32uint32>(const v32uint32 &v, unsigned idx) { return ::extract_v8uint32(v, idx);   };
template <> inline auto vector_extract<8,   v16int32>(const  v16int32 &v, unsigned idx) { return ::extract_v8int32(v, idx);    };
template <> inline auto vector_extract<8,  v16uint32>(const v16uint32 &v, unsigned idx) { return ::extract_v8uint32(v, idx);   };
template <> inline auto vector_extract<4,   v16int32>(const  v16int32 &v, unsigned idx) { return ::extract_v4int32(v, idx);    };
template <> inline auto vector_extract<4,  v16uint32>(const v16uint32 &v, unsigned idx) { return ::extract_v4uint32(v, idx);   };
template <> inline auto vector_extract<4,    v8int32>(const   v8int32 &v, unsigned idx) { return ::extract_v4int32(v, idx);    };
template <> inline auto vector_extract<4,   v8uint32>(const  v8uint32 &v, unsigned idx) { return ::extract_v4uint32(v, idx);   };

#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
template <> inline auto vector_extract<16, v32cint16>(const v32cint16 &v, unsigned idx) { return ::extract_v16cint16(v, idx);  };
template <> inline auto vector_extract<8,  v32cint16>(const v32cint16 &v, unsigned idx) { return ::extract_v8cint16(v, idx);   };
template <> inline auto vector_extract<8,  v16cint16>(const v16cint16 &v, unsigned idx) { return ::extract_v8cint16(v, idx);   };
template <> inline auto vector_extract<4,  v16cint16>(const v16cint16 &v, unsigned idx) { return ::extract_v4cint16(v, idx );  };
template <> inline auto vector_extract<4,   v8cint16>(const  v8cint16 &v, unsigned idx) { return ::extract_v4cint16(v, idx);   };

template <> inline auto vector_extract<8,  v16cint32>(const  v16cint32 &v, unsigned idx) { return ::extract_v8cint32(v, idx);  };
template <> inline auto vector_extract<4,  v16cint32>(const  v16cint32 &v, unsigned idx) { return ::extract_v4cint32(v, idx);  };
template <> inline auto vector_extract<4,   v8cint32>(const   v8cint32 &v, unsigned idx) { return ::extract_v4cint32(v, idx);  };
template <> inline auto vector_extract<2,   v8cint32>(const   v8cint32 &v, unsigned idx) { return ::extract_v2cint32(v, idx ); };
template <> inline auto vector_extract<2,   v4cint32>(const   v4cint32 &v, unsigned idx) { return ::extract_v2cint32(v, idx);  };
#endif

template <> inline auto vector_extract<128,  v256int4>(const  v256int4 &v, unsigned idx) { return ::extract_v128int4(v, idx);  };
template <> inline auto vector_extract<128, v256uint4>(const v256uint4 &v, unsigned idx) { return ::extract_v128uint4(v, idx); };
template <> inline auto vector_extract<64,   v256int4>(const  v256int4 &v, unsigned idx) { return ::extract_v64int4(v, idx);   };
template <> inline auto vector_extract<64,  v256uint4>(const v256uint4 &v, unsigned idx) { return ::extract_v64uint4(v, idx);  };
template <> inline auto vector_extract<64,   v128int4>(const  v128int4 &v, unsigned idx) { return ::extract_v64int4(v, idx);   };
template <> inline auto vector_extract<64,  v128uint4>(const v128uint4 &v, unsigned idx) { return ::extract_v64uint4(v, idx);  };
template <> inline auto vector_extract<32,   v128int4>(const  v128int4 &v, unsigned idx) { return ::extract_v32int4(v, idx );  };
template <> inline auto vector_extract<32,  v128uint4>(const v128uint4 &v, unsigned idx) { return ::extract_v32uint4(v, idx ); };
template <> inline auto vector_extract<32,    v64int4>(const   v64int4 &v, unsigned idx) { return ::extract_v32int4(v, idx);   };
template <> inline auto vector_extract<32,   v64uint4>(const  v64uint4 &v, unsigned idx) { return ::extract_v32uint4(v, idx);  };

template <> inline auto vector_extract<32, v64bfloat16>(const v64bfloat16 &v, unsigned idx) { return ::extract_v32bfloat16(v, idx); };
template <> inline auto vector_extract<16, v64bfloat16>(const v64bfloat16 &v, unsigned idx) { return ::extract_v16bfloat16(v, idx); };
template <> inline auto vector_extract<16, v32bfloat16>(const v32bfloat16 &v, unsigned idx) { return ::extract_v16bfloat16(v, idx); };
template <> inline auto vector_extract<8,  v32bfloat16>(const v32bfloat16 &v, unsigned idx) { return ::extract_v8bfloat16(v, idx);  };
template <> inline auto vector_extract<8,  v16bfloat16>(const v16bfloat16 &v, unsigned idx) { return ::extract_v8bfloat16(v, idx);  };

#if __AIE_API_BF8_SUPPORT__
template <> inline auto vector_extract<64, v128bfloat8>(const v128bfloat8  &v, unsigned idx) { return ::extract_v64bfloat8(v, idx); };
template <> inline auto vector_extract<32, v128bfloat8>(const v128bfloat8  &v, unsigned idx) { return ::extract_v32bfloat8(v, idx); };
template <> inline auto vector_extract<32,  v64bfloat8>(const  v64bfloat8  &v, unsigned idx) { return ::extract_v32bfloat8(v, idx); };
template <> inline auto vector_extract<16,  v64bfloat8>(const  v64bfloat8  &v, unsigned idx) { return ::extract_v16bfloat8(v, idx); };
template <> inline auto vector_extract<16,  v32bfloat8>(const  v32bfloat8  &v, unsigned idx) { return ::extract_v16bfloat8(v, idx); };
#endif

#if __AIE_API_FP8_SUPPORT__
template <> inline auto vector_extract<64, v128float8>(const v128float8 &v, unsigned idx) { return ::extract_v64float8(v, idx); };
template <> inline auto vector_extract<32, v128float8>(const v128float8 &v, unsigned idx) { return ::extract_v32float8(v, idx); };
template <> inline auto vector_extract<32,  v64float8>(const  v64float8 &v, unsigned idx) { return ::extract_v32float8(v, idx); };
template <> inline auto vector_extract<16,  v64float8>(const  v64float8 &v, unsigned idx) { return ::extract_v16float8(v, idx); };
template <> inline auto vector_extract<16,  v32float8>(const  v32float8 &v, unsigned idx) { return ::extract_v16float8(v, idx); };
#endif

#if __AIE_API_SMALLFP_SUPPORT__
template <> inline auto vector_extract<128, v256float4>(const v256float4 &v, unsigned idx) { return ::extract_v128float4(v, idx); };
template <> inline auto vector_extract<64, v128float4>(const v128float4 &v, unsigned idx) { return ::extract_v64float4(v, idx); };
template <> inline auto vector_extract<64, v256float4>(const v256float4 &v, unsigned idx) { return ::extract_v64float4(v, idx); };
template <> inline auto vector_extract<32, v256float4>(const v256float4 &v, unsigned idx) { return ::extract_v32float4(::extract_v128float4(v, idx/4), idx%4);};
template <> inline auto vector_extract<32, v128float4>(const v128float4 &v, unsigned idx) { return ::extract_v32float4(v, idx); };
template <> inline auto vector_extract<32,  v64float4>(const  v64float4 &v, unsigned idx) { return ::extract_v32float4(v, idx); };

template <> inline auto vector_extract<64, v128float6>(const v128float6 &v, unsigned idx) { return ::extract_v64float6(v, idx); };
template <> inline auto vector_extract<32, v128float6>(const v128float6 &v, unsigned idx) { return ::extract_v32float6(v, idx); };
template <> inline auto vector_extract<32,  v64float6>(const  v64float6 &v, unsigned idx) { return ::extract_v32float6(v, idx); };
template <> inline auto vector_extract<16,  v64float6>(const  v64float6 &v, unsigned idx) { return ::extract_v16float6(v, idx); };
template <> inline auto vector_extract<16,  v32float6>(const  v32float6 &v, unsigned idx) { return ::extract_v16float6(v, idx); };
#endif

#if __AIE_API_FP16_SUPPORT__
template <> inline auto vector_extract<32, v64float16>(const v64float16 &v, unsigned idx) { return ::extract_v32float16(v, idx); };
template <> inline auto vector_extract<16, v64float16>(const v64float16 &v, unsigned idx) { return ::extract_v16float16(v, idx); };
template <> inline auto vector_extract<16, v32float16>(const v32float16 &v, unsigned idx) { return ::extract_v16float16(v, idx); };
template <> inline auto vector_extract<8,  v32float16>(const v32float16 &v, unsigned idx) { return ::extract_v8float16(v, idx);  };
template <> inline auto vector_extract<8,  v16float16>(const v16float16 &v, unsigned idx) { return ::extract_v8float16(v, idx);  };
#endif

#if __AIE_API_FP32_EMULATION__ || __AIE_API_FP32_SUPPORT__
template <> inline auto vector_extract<16, v32float>(const v32float &v, unsigned idx) { return ::extract_v16float(v, idx); };
template <> inline auto vector_extract<8,  v32float>(const v32float &v, unsigned idx) { return ::extract_v8float(v, idx);  };
template <> inline auto vector_extract<8,  v16float>(const v16float &v, unsigned idx) { return ::extract_v8float(v, idx);  };
template <> inline auto vector_extract<4,  v16float>(const v16float &v, unsigned idx) { return ::extract_v4float(v, idx);  };
template <> inline auto vector_extract<4,   v8float>(const  v8float &v, unsigned idx) { return ::extract_v4float(v, idx);  };
#endif

#if __AIE_API_COMPLEX_FP32_EMULATION__
#if __AIE_API_CBF16_SUPPORT__
template <> inline auto vector_extract<16, v32cbfloat16>(const v32cbfloat16 &v, unsigned idx) { return ::extract_v16cbfloat16(v, idx); };
template <> inline auto vector_extract<8,  v32cbfloat16>(const v32cbfloat16 &v, unsigned idx) { return ::extract_v8cbfloat16(v, idx);  };
template <> inline auto vector_extract<8,  v16cbfloat16>(const v16cbfloat16 &v, unsigned idx) { return ::extract_v8cbfloat16(v, idx);  };
template <> inline auto vector_extract<4,  v16cbfloat16>(const v16cbfloat16 &v, unsigned idx) { return ::extract_v4cbfloat16(v, idx);  };
template <> inline auto vector_extract<4,   v8cbfloat16>(const  v8cbfloat16 &v, unsigned idx) { return ::extract_v4cbfloat16(v, idx);  };
#endif

template <> inline auto vector_extract<8, v16cfloat>(const v16cfloat &v, unsigned idx) { return ::extract_v8cfloat(v, idx); };
template <> inline auto vector_extract<4, v16cfloat>(const v16cfloat &v, unsigned idx) { return ::extract_v4cfloat(v, idx); };
template <> inline auto vector_extract<4,  v8cfloat>(const  v8cfloat &v, unsigned idx) { return ::extract_v4cfloat(v, idx); };
template <> inline auto vector_extract<2,  v8cfloat>(const  v8cfloat &v, unsigned idx) { return ::extract_v2cfloat(v, idx); };
template <> inline auto vector_extract<2,  v4cfloat>(const  v4cfloat &v, unsigned idx) { return ::extract_v2cfloat(v, idx); };
#endif

#if __AIE_API_SMALLINT_SUPPORT__
template <> inline auto vector_extract<512,  v1024int1>(const  v1024int1 &v, unsigned idx) { return ::extract_v512int1(v, idx);  };
template <> inline auto vector_extract<512, v1024uint1>(const v1024uint1 &v, unsigned idx) { return ::extract_v512uint1(v, idx); };
template <> inline auto vector_extract<256,  v1024int1>(const  v1024int1 &v, unsigned idx) { return ::extract_v256int1(v, idx);  };
template <> inline auto vector_extract<256, v1024uint1>(const v1024uint1 &v, unsigned idx) { return ::extract_v256uint1(v, idx); };
template <> inline auto vector_extract<128,  v1024int1>(const  v1024int1 &v, unsigned idx) { return ::extract_v128int1(::extract_v256int1(v, idx/2), idx%2);   };
template <> inline auto vector_extract<128, v1024uint1>(const v1024uint1 &v, unsigned idx) { return ::extract_v128uint1(::extract_v256uint1(v, idx/2), idx%2); };
template <> inline auto vector_extract<256,   v512int1>(const   v512int1 &v, unsigned idx) { return ::extract_v256int1(v, idx);  };
template <> inline auto vector_extract<256,  v512uint1>(const  v512uint1 &v, unsigned idx) { return ::extract_v256uint1(v, idx); };
template <> inline auto vector_extract<128,   v512int1>(const   v512int1 &v, unsigned idx) { return ::extract_v128int1(v, idx);  };
template <> inline auto vector_extract<128,  v512uint1>(const  v512uint1 &v, unsigned idx) { return ::extract_v128uint1(v, idx); };
template <> inline auto vector_extract<128,   v256int1>(const   v256int1 &v, unsigned idx) { return ::extract_v128int1(v, idx);  };
template <> inline auto vector_extract<128,  v256uint1>(const  v256uint1 &v, unsigned idx) { return ::extract_v128uint1(v, idx); };

template <> inline auto vector_extract<256,  v512int2>(const  v512int2 &v, unsigned idx) { return ::extract_v256int2(v, idx);  };
template <> inline auto vector_extract<256, v512uint2>(const v512uint2 &v, unsigned idx) { return ::extract_v256uint2(v, idx); };
template <> inline auto vector_extract<128,  v512int2>(const  v512int2 &v, unsigned idx) { return ::extract_v128int2(v, idx);  };
template <> inline auto vector_extract<128, v512uint2>(const v512uint2 &v, unsigned idx) { return ::extract_v128uint2(v, idx); };
template <> inline auto vector_extract< 64,  v512int2>(const  v512int2 &v, unsigned idx) { return ::extract_v64int2(::extract_v128int2(v, idx/2), idx%2);  };
template <> inline auto vector_extract< 64, v512uint2>(const v512uint2 &v, unsigned idx) { return ::extract_v64uint2(::extract_v128uint2(v, idx/2), idx%2); };
template <> inline auto vector_extract<128,  v256int2>(const  v256int2 &v, unsigned idx) { return ::extract_v128int2(v, idx);  };
template <> inline auto vector_extract<128, v256uint2>(const v256uint2 &v, unsigned idx) { return ::extract_v128uint2(v, idx); };
template <> inline auto vector_extract< 64,  v256int2>(const  v256int2 &v, unsigned idx) { return ::extract_v64int2(v, idx);   };
template <> inline auto vector_extract< 64, v256uint2>(const v256uint2 &v, unsigned idx) { return ::extract_v64uint2(v, idx);  };
template <> inline auto vector_extract< 64,  v128int2>(const  v128int2 &v, unsigned idx) { return ::extract_v64int2(v, idx);   };
template <> inline auto vector_extract< 64, v128uint2>(const v128uint2 &v, unsigned idx) { return ::extract_v64uint2(v, idx);  };
#endif

template <typename T, unsigned Elems> struct vector_set;
template <> struct vector_set<int8,     128> { static v128int8    run(const v32int8     &v, unsigned idx) { return ::set_v128int8(idx, v);    }
                                               static v128int8    run(const v64int8     &v, unsigned idx) { return ::set_v128int8(idx, v);    } };
template <> struct vector_set<uint8,    128> { static v128uint8   run(const v32uint8    &v, unsigned idx) { return ::set_v128uint8(idx, v);   }
                                               static v128uint8   run(const v64uint8    &v, unsigned idx) { return ::set_v128uint8(idx, v);   } };
template <> struct vector_set<int8,      64> { static v64int8     run(const v16int8     &v, unsigned idx) { return ::set_v64int8(idx, v);     }
                                               static v64int8     run(const v32int8     &v, unsigned idx) { return ::set_v64int8(idx, v);     } };
template <> struct vector_set<uint8,     64> { static v64uint8    run(const v16uint8    &v, unsigned idx) { return ::set_v64uint8(idx, v);    }
                                               static v64uint8    run(const v32uint8    &v, unsigned idx) { return ::set_v64uint8(idx, v);    } };
template <> struct vector_set<int8,      32> { static v32int8     run(const v16int8     &v, unsigned idx) { return ::set_v32int8(idx, v);     } };
template <> struct vector_set<uint8,     32> { static v32uint8    run(const v16uint8    &v, unsigned idx) { return ::set_v32uint8(idx, v);    } };

template <> struct vector_set<int16,     64> { static v64int16    run(const v16int16    &v, unsigned idx) { return ::set_v64int16(idx, v);    }
                                               static v64int16    run(const v32int16    &v, unsigned idx) { return ::set_v64int16(idx, v);    } };
template <> struct vector_set<uint16,    64> { static v64uint16   run(const v16uint16   &v, unsigned idx) { return ::set_v64uint16(idx, v);   }
                                               static v64uint16   run(const v32uint16   &v, unsigned idx) { return ::set_v64uint16(idx, v);   } };
template <> struct vector_set<int16,     32> { static v32int16    run(const v8int16     &v, unsigned idx) { return ::set_v32int16(idx, v);    }
                                               static v32int16    run(const v16int16    &v, unsigned idx) { return ::set_v32int16(idx, v);    } };
template <> struct vector_set<uint16,    32> { static v32uint16   run(const v8uint16    &v, unsigned idx) { return ::set_v32uint16(idx, v);   }
                                               static v32uint16   run(const v16uint16   &v, unsigned idx) { return ::set_v32uint16(idx, v);   } };
template <> struct vector_set<int16,     16> { static v16int16    run(const v8int16     &v, unsigned idx) { return ::set_v16int16(idx, v);    } };
template <> struct vector_set<uint16,    16> { static v16uint16   run(const v8uint16    &v, unsigned idx) { return ::set_v16uint16(idx, v);   } };

template <> struct vector_set<int32,     32> { static v32int32    run(const v8int32     &v, unsigned idx) { return ::set_v32int32(idx, v);    }
                                               static v32int32    run(const v16int32    &v, unsigned idx) { return ::set_v32int32(idx, v);    } };
template <> struct vector_set<uint32,    32> { static v32uint32   run(const v8uint32    &v, unsigned idx) { return ::set_v32uint32(idx, v);   }
                                               static v32uint32   run(const v16uint32   &v, unsigned idx) { return ::set_v32uint32(idx, v);   } };
template <> struct vector_set<int32,     16> { static v16int32    run(const v4int32     &v, unsigned idx) { return ::set_v16int32(idx, v);    }
                                               static v16int32    run(const v8int32     &v, unsigned idx) { return ::set_v16int32(idx, v);    } };
template <> struct vector_set<uint32,    16> { static v16uint32   run(const v4uint32    &v, unsigned idx) { return ::set_v16uint32(idx, v);   }
                                               static v16uint32   run(const v8uint32    &v, unsigned idx) { return ::set_v16uint32(idx, v);   } };
template <> struct vector_set<int32,      8> { static v8int32     run(const v4int32     &v, unsigned idx) { return ::set_v8int32(idx, v);     } };
template <> struct vector_set<uint32,     8> { static v8uint32    run(const v4uint32    &v, unsigned idx) { return ::set_v8uint32(idx, v);    } };

#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
template <> struct vector_set<cint16,    32> { static v32cint16   run(const v8cint16    &v, unsigned idx) { return ::set_v32cint16(idx, v);   }
                                               static v32cint16   run(const v16cint16   &v, unsigned idx) { return ::set_v32cint16(idx, v);   } };
template <> struct vector_set<cint16,    16> { static v16cint16   run(const v4cint16    &v, unsigned idx) { return ::set_v16cint16(idx, v);   }
                                               static v16cint16   run(const v8cint16    &v, unsigned idx) { return ::set_v16cint16(idx, v);   } };
template <> struct vector_set<cint16,     8> { static v8cint16    run(const v4cint16    &v, unsigned idx) { return ::set_v8cint16(idx, v);    } };

template <> struct vector_set<cint32,    16> { static v16cint32   run(const v4cint32    &v, unsigned idx) { return ::set_v16cint32(idx, v);   }
                                               static v16cint32   run(const v8cint32    &v, unsigned idx) { return ::set_v16cint32(idx, v);   } };
template <> struct vector_set<cint32,     8> { static v8cint32    run(const v2cint32    &v, unsigned idx) { return ::set_v8cint32(idx, v);    }
                                               static v8cint32    run(const v4cint32    &v, unsigned idx) { return ::set_v8cint32(idx, v);    } };
template <> struct vector_set<cint32,     4> { static v4cint32    run(const v2cint32    &v, unsigned idx) { return ::set_v4cint32(idx, v);    } };
#endif

template <> struct vector_set<bfloat16,  64> { static v64bfloat16 run(const v16bfloat16 &v, unsigned idx) { return ::set_v64bfloat16(idx, v);  }
                                               static v64bfloat16 run(const v32bfloat16 &v, unsigned idx) { return ::set_v64bfloat16(idx, v);  } };
template <> struct vector_set<bfloat16,  32> { static v32bfloat16 run(const v8bfloat16  &v, unsigned idx) { return ::set_v32bfloat16(idx, v);  }
                                               static v32bfloat16 run(const v16bfloat16 &v, unsigned idx) { return ::set_v32bfloat16(idx, v);  } };
template <> struct vector_set<bfloat16,  16> { static v16bfloat16 run(const v8bfloat16  &v, unsigned idx) { return ::set_v16bfloat16(idx, v);  } };

#if __AIE_API_FP8_SUPPORT__
template <> struct vector_set<float8,   128> { static v128float8 run(const v32float8  &v, unsigned idx) { return ::set_v128float8(idx, v); }
                                               static v128float8 run(const v64float8  &v, unsigned idx) { return ::set_v128float8(idx, v); } };
template <> struct vector_set<float8,    64> { static v64float8  run(const v16float8  &v, unsigned idx) { return ::set_v64float8(idx, v);  }
                                               static v64float8  run(const v32float8  &v, unsigned idx) { return ::set_v64float8(idx, v);  } };
template <> struct vector_set<float8,    32> { static v32float8  run(const v16float8  &v, unsigned idx) { return ::set_v32float8(idx, v);  } };
#endif

#if __AIE_API_SMALLFP_SUPPORT__
template <> struct vector_set<float4,   256> { static v256float4 run(const v32float4  &v, unsigned idx) { return ::set_v256float4(idx%4, ::set_v128float4(idx/4, v)); }
                                               static v256float4 run(const v64float4  &v, unsigned idx) { return ::set_v256float4(idx, v); }
                                               static v256float4 run(const v128float4  &v, unsigned idx) { return ::set_v256float4(idx, v); }  };

template <> struct vector_set<float4,   128> { static v128float4 run(const v32float4  &v, unsigned idx) { return ::set_v128float4(idx, v); }
                                               static v128float4 run(const v64float4  &v, unsigned idx) { return ::set_v128float4(idx, v); } };

template <> struct vector_set<float4,    64> { static v64float4  run(const v32float4  &v, unsigned idx) { return ::set_v64float4(idx, v);  } };

template <> struct vector_set<float6,   128> { static v128float6 run(const v32float6  &v, unsigned idx) { return ::set_v128float6(idx, v); }
                                               static v128float6 run(const v64float6  &v, unsigned idx) { return ::set_v128float6(idx, v); } };
template <> struct vector_set<float6,    64> { static v64float6  run(const v16float6  &v, unsigned idx) { return ::set_v64float6(idx, v);  }
                                               static v64float6  run(const v32float6  &v, unsigned idx) { return ::set_v64float6(idx, v);  } };
template <> struct vector_set<float6,    32> { static v32float6  run(const v16float6  &v, unsigned idx) { return ::set_v32float6(idx, v);  } };
#endif

#if __AIE_API_BF8_SUPPORT__
template <> struct vector_set<bfloat8,  128> { static v128bfloat8 run(const v32bfloat8 &v, unsigned idx) { return ::set_v128bfloat8(idx, v); }
                                               static v128bfloat8 run(const v64bfloat8 &v, unsigned idx) { return ::set_v128bfloat8(idx, v); } };
template <> struct vector_set<bfloat8,   64> { static v64bfloat8  run(const v16bfloat8 &v, unsigned idx) { return ::set_v64bfloat8(idx, v);  }
                                               static v64bfloat8  run(const v32bfloat8 &v, unsigned idx) { return ::set_v64bfloat8(idx, v);  } };
template <> struct vector_set<bfloat8,   32> { static v32bfloat8  run(const v16bfloat8 &v, unsigned idx) { return ::set_v32bfloat8(idx, v);  } };
#endif

#if __AIE_API_FP16_SUPPORT__
template <> struct vector_set<float16,   64> { static v64float16 run(const v16float16 &v, unsigned idx) { return ::set_v64float16(idx, v); }
                                               static v64float16 run(const v32float16 &v, unsigned idx) { return ::set_v64float16(idx, v); } };
template <> struct vector_set<float16,   32> { static v32float16 run(const v8float16  &v, unsigned idx) { return ::set_v32float16(idx, v); }
                                               static v32float16 run(const v16float16 &v, unsigned idx) { return ::set_v32float16(idx, v); } };
template <> struct vector_set<float16,   16> { static v16float16 run(const v8float16  &v, unsigned idx) { return ::set_v16float16(idx, v); } };
#endif

#if __AIE_API_FP32_EMULATION__ || __AIE_API_FP32_SUPPORT__
//TODO: Add v4float into v32float when intrinsic available (CRVO-4522)
template <> struct vector_set<float,     32> { static v32float    run(const v8float     &v, unsigned idx) { return ::set_v32float(idx, v);    }
                                               static v32float    run(const v16float    &v, unsigned idx) { return ::set_v32float(idx, v);    } };
template <> struct vector_set<float,     16> { static v16float    run(const v8float     &v, unsigned idx) { return ::set_v16float(idx, v);    }
                                               static v16float    run(const v4float     &v, unsigned idx) { return ::set_v16float(idx, v);    } };
template <> struct vector_set<float,      8> { static v8float     run(const v4float     &v, unsigned idx) { return ::set_v8float(idx, v);     } };
#endif

#if __AIE_API_COMPLEX_FP32_EMULATION__
#if __AIE_API_CBF16_SUPPORT__
template <> struct vector_set<cbfloat16,  32> { static v32cbfloat16 run(const v8cbfloat16  &v, unsigned idx) { return ::set_v32cbfloat16(idx, v); }
                                                static v32cbfloat16 run(const v16cbfloat16 &v, unsigned idx) { return ::set_v32cbfloat16(idx, v); } };
template <> struct vector_set<cbfloat16,  16> { static v16cbfloat16 run(const v4cbfloat16  &v, unsigned idx) { return ::set_v16cbfloat16(idx, v); }
                                                static v16cbfloat16 run(const v8cbfloat16  &v, unsigned idx) { return ::set_v16cbfloat16(idx, v); } };
template <> struct vector_set<cbfloat16,   8> { static v8cbfloat16  run(const v4cbfloat16  &v, unsigned idx) { return ::set_v8cbfloat16(idx, v);  } };
#endif

//TODO: Add v2cfloat into v32float when intrinsic available (CRVO-4522)
template <> struct vector_set<cfloat,    16> { static v16cfloat   run(const v4cfloat    &v, unsigned idx) { return ::set_v16cfloat(idx, v);   }
                                               static v16cfloat   run(const v8cfloat    &v, unsigned idx) { return ::set_v16cfloat(idx, v);   } };
template <> struct vector_set<cfloat,     8> { static v8cfloat    run(const v4cfloat    &v, unsigned idx) { return ::set_v8cfloat(idx, v);    }
                                               static v8cfloat    run(const v2cfloat    &v, unsigned idx) { return ::set_v8cfloat(idx, v);    } };
template <> struct vector_set<cfloat,     4> { static v4cfloat    run(const v2cfloat    &v, unsigned idx) { return ::set_v4cfloat(idx, v);    } };
#endif

template <> struct vector_set<int4,     256> { static v256int4    run(const v64int4     &v, unsigned idx) { return ::set_v256int4(idx, v);    }
                                               static v256int4    run(const v128int4    &v, unsigned idx) { return ::set_v256int4(idx, v);    } };
template <> struct vector_set<uint4,    256> { static v256uint4   run(const v64uint4    &v, unsigned idx) { return ::set_v256uint4(idx, v);   }
                                               static v256uint4   run(const v128uint4   &v, unsigned idx) { return ::set_v256uint4(idx, v);   } };
template <> struct vector_set<int4,     128> { static v128int4    run(const v32int4     &v, unsigned idx) { return ::set_v128int4(idx, v);    }
                                               static v128int4    run(const v64int4     &v, unsigned idx) { return ::set_v128int4(idx, v);    } };
template <> struct vector_set<uint4,    128> { static v128uint4   run(const v32uint4    &v, unsigned idx) { return ::set_v128uint4(idx, v);   }
                                               static v128uint4   run(const v64uint4    &v, unsigned idx) { return ::set_v128uint4(idx, v);   } };
template <> struct vector_set<int4,      64> { static v64int4     run(const v32int4     &v, unsigned idx) { return ::set_v64int4(idx, v);     } };
template <> struct vector_set<uint4,     64> { static v64uint4    run(const v32uint4    &v, unsigned idx) { return ::set_v64uint4(idx, v);    } };

#if __AIE_API_SMALLINT_SUPPORT__
template <> struct vector_set<int1,    1024> { static v1024int1   run(const v128int1    &v, unsigned idx) { return ::set_v1024int1(idx%2, ::set_v512int1(idx/2, v)); }
                                               static v1024int1   run(const v256int1    &v, unsigned idx) { return ::set_v1024int1(idx, v);   }
                                               static v1024int1   run(const v512int1    &v, unsigned idx) { return ::set_v1024int1(idx, v);   } };
template <> struct vector_set<int1,     512> { static v512int1    run(const v128int1    &v, unsigned idx) { return ::set_v512int1(idx, v);    }
                                               static v512int1    run(const v256int1    &v, unsigned idx) { return ::set_v512int1(idx, v);    } };
template <> struct vector_set<int1,     256> { static v256int1    run(const v128int1    &v, unsigned idx) { return ::set_v256int1(idx, v);    } };
template <> struct vector_set<uint1,   1024> { static v1024uint1  run(const v128uint1   &v, unsigned idx) { return ::set_v1024uint1(idx%2, ::set_v512uint1(idx/2, v)); }
                                               static v1024uint1  run(const v256uint1   &v, unsigned idx) { return ::set_v1024uint1(idx, v);  }
                                               static v1024uint1  run(const v512uint1   &v, unsigned idx) { return ::set_v1024uint1(idx, v);  } };
template <> struct vector_set<uint1,    512> { static v512uint1   run(const v128uint1   &v, unsigned idx) { return ::set_v512uint1(idx, v);   }
                                               static v512uint1   run(const v256uint1   &v, unsigned idx) { return ::set_v512uint1(idx, v);   } };
template <> struct vector_set<uint1,    256> { static v256uint1   run(const v128uint1   &v, unsigned idx) { return ::set_v256uint1(idx, v);   } };

template <> struct vector_set<int2,     512> { static v512int2    run(const  v64int2    &v, unsigned idx) { return ::set_v512int2(idx%2, ::set_v256int2(idx/2, v)); }
                                               static v512int2    run(const v128int2    &v, unsigned idx) { return ::set_v512int2(idx, v);   }
                                               static v512int2    run(const v256int2    &v, unsigned idx) { return ::set_v512int2(idx, v);   } };
template <> struct vector_set<int2,     256> { static v256int2    run(const v128int2    &v, unsigned idx) { return ::set_v256int2(idx, v);  }
                                               static v256int2    run(const  v64int2    &v, unsigned idx) { return ::set_v256int2(idx, v);  } };
template <> struct vector_set<int2,     128> { static v128int2    run(const  v64int2    &v, unsigned idx) { return ::set_v128int2(idx, v);  } };
template <> struct vector_set<uint2,    512> { static v512uint2   run(const  v64uint2   &v, unsigned idx) { return ::set_v512uint2(idx%2, ::set_v256uint2(idx/2, v)); }
                                               static v512uint2   run(const v128uint2   &v, unsigned idx) { return ::set_v512uint2(idx, v); }
                                               static v512uint2   run(const v256uint2   &v, unsigned idx) { return ::set_v512uint2(idx, v); } };
template <> struct vector_set<uint2,    256> { static v256uint2   run(const v128uint2   &v, unsigned idx) { return ::set_v256uint2(idx, v); }
                                               static v256uint2   run(const  v64uint2   &v, unsigned idx) { return ::set_v256uint2(idx, v); } };
template <> struct vector_set<uint2,    128> { static v128uint2   run(const  v64uint2   &v, unsigned idx) { return ::set_v128uint2(idx, v); } };
#endif

// For integer vectors, ::insert intrinsic takes a 32bit integer argument as input value regardless of the vector lane width
// This operator type acts as an adaptor that explicitly performs the conversion
// Otherwise, an implicit conversion would take place, which can cause ambiguous overload resolution if vector types are
// convertible (this happens with peano)
//
// For Chess, this does not apply to AIE2, but to all later architectures
// For Peano, this applies to only AIE4
template <typename T, unsigned Elems>
struct vector_insert_cast_arg { using type = T; };

#if (__AIECC__ && (__AIE_ARCH__ == 40 || __AIE_ARCH__ == 42)) || (!__AIECC__ && __AIE_ARCH__ != 20)
template <unsigned Elems> struct vector_insert_cast_arg<int8, Elems>   { using type = int; };
template <unsigned Elems> struct vector_insert_cast_arg<uint8, Elems>  { using type = unsigned int; };
template <unsigned Elems> struct vector_insert_cast_arg<int16, Elems>  { using type = int; };
template <unsigned Elems> struct vector_insert_cast_arg<uint16, Elems> { using type = unsigned int; };
#endif

template <typename T, unsigned Elems>
struct vector_elem_insert {
    using vector_t = native_vector_type_t<T, Elems>;
    using insert_t = typename vector_insert_cast_arg<T, Elems>::type;

    __aie_inline
    static vector_t run(const vector_t &v, unsigned idx, T elem)
    {
        return ::insert(v,
                        static_cast<int>(idx),
                        static_cast<insert_t>(elem));
    }
};

// Forward declaration, used in vector::push
template <unsigned TypeBits, typename T, unsigned Elems>
struct shuffle_up_fill_bits_impl;

// Forward declaration, used in vector::upd_all
template <unsigned TypeBits, typename T, unsigned Elems>
struct shuffle_down_fill_bits_impl;

template <typename DstT, unsigned DstElems, typename T>
__aie_inline
static vector_storage_t<DstT, DstElems> vector_cast_helper(T &&from)
{
    static constexpr unsigned max_intrinsic_elems = max_intrinsic_vector_elems<DstT>::value;
    static constexpr unsigned chunks              = DstElems / max_intrinsic_elems;

    // FIXME: this function should be restricted to take simple/non-composite storage types.
    // Composite storage types should just run apply_tuple() and vector::split() at the caller function.
    if constexpr (DstElems > max_intrinsic_elems) {
        return utils::make_array<chunks>([](auto f) __aie_inline { return vector_cast_helper<DstT, max_intrinsic_elems>(f); }, from);
    }

    // else needed to prevent compile-time errors on aie2
    else {
    if constexpr (std::is_same_v<DstT, int8> && DstElems ==  16) return  v16int8(from);
    if constexpr (std::is_same_v<DstT, int8> && DstElems ==  32) return  v32int8(from);
    if constexpr (std::is_same_v<DstT, int8> && DstElems ==  64) return  v64int8(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, int8> && DstElems == 128) return v128int8(from);
#endif

    if constexpr (std::is_same_v<DstT, uint8> && DstElems ==  16) return  v16uint8(from);
    if constexpr (std::is_same_v<DstT, uint8> && DstElems ==  32) return  v32uint8(from);
    if constexpr (std::is_same_v<DstT, uint8> && DstElems ==  64) return  v64uint8(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, uint8> && DstElems == 128) return v128uint8(from);
#endif

    if constexpr (std::is_same_v<DstT, int16> && DstElems ==  8) return  v8int16(from);
    if constexpr (std::is_same_v<DstT, int16> && DstElems == 16) return v16int16(from);
    if constexpr (std::is_same_v<DstT, int16> && DstElems == 32) return v32int16(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, int16> && DstElems == 64) return v64int16(from);
#endif

    if constexpr (std::is_same_v<DstT, uint16> && DstElems ==  8) return  v8uint16(from);
    if constexpr (std::is_same_v<DstT, uint16> && DstElems == 16) return v16uint16(from);
    if constexpr (std::is_same_v<DstT, uint16> && DstElems == 32) return v32uint16(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, uint16> && DstElems == 64) return v64uint16(from);
#endif

    if constexpr (std::is_same_v<DstT, int32> && DstElems ==  4) return  v4int32(from);
    if constexpr (std::is_same_v<DstT, int32> && DstElems ==  8) return  v8int32(from);
    if constexpr (std::is_same_v<DstT, int32> && DstElems == 16) return v16int32(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, int32> && DstElems == 32) return v32int32(from);
#endif

    if constexpr (std::is_same_v<DstT, uint32> && DstElems ==  4) return  v4uint32(from);
    if constexpr (std::is_same_v<DstT, uint32> && DstElems ==  8) return  v8uint32(from);
    if constexpr (std::is_same_v<DstT, uint32> && DstElems == 16) return v16uint32(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, uint32> && DstElems == 32) return v32uint32(from);
#endif

#if __AIE_API_COMPLEX_VECTOR_SUPPORT__
    if constexpr (std::is_same_v<DstT, cint16> && DstElems ==  4) return  v4cint16(from);
    if constexpr (std::is_same_v<DstT, cint16> && DstElems ==  8) return  v8cint16(from);
    if constexpr (std::is_same_v<DstT, cint16> && DstElems == 16) return v16cint16(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, cint16> && DstElems == 32) return v32cint16(from);
#endif

    if constexpr (std::is_same_v<DstT, cint32> && DstElems ==  2) return  v2cint32(from);
    if constexpr (std::is_same_v<DstT, cint32> && DstElems ==  4) return  v4cint32(from);
    if constexpr (std::is_same_v<DstT, cint32> && DstElems ==  8) return  v8cint32(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, cint32> && DstElems == 16) return v16cint32(from);
#endif
#endif

    if constexpr (std::is_same_v<DstT, int4> && DstElems ==  32) return  v32int4(from);
    if constexpr (std::is_same_v<DstT, int4> && DstElems ==  64) return  v64int4(from);
    if constexpr (std::is_same_v<DstT, int4> && DstElems == 128) return v128int4(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, int4> && DstElems == 256) return v256int4(from);
#endif

    if constexpr (std::is_same_v<DstT, uint4> && DstElems ==  32) return  v32uint4(from);
    if constexpr (std::is_same_v<DstT, uint4> && DstElems ==  64) return  v64uint4(from);
    if constexpr (std::is_same_v<DstT, uint4> && DstElems == 128) return v128uint4(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, uint4> && DstElems == 256) return v256uint4(from);
#endif

    if constexpr (std::is_same_v<DstT, bfloat16> && DstElems ==  8) return  v8bfloat16(from);
    if constexpr (std::is_same_v<DstT, bfloat16> && DstElems == 16) return v16bfloat16(from);
    if constexpr (std::is_same_v<DstT, bfloat16> && DstElems == 32) return v32bfloat16(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, bfloat16> && DstElems == 64) return v64bfloat16(from);
#endif

#if __AIE_API_FP8_SUPPORT__
    if constexpr (std::is_same_v<DstT, float8 > && DstElems ==  16) return  v16float8(from);
    if constexpr (std::is_same_v<DstT, float8 > && DstElems ==  32) return  v32float8(from);
    if constexpr (std::is_same_v<DstT, float8 > && DstElems ==  64) return  v64float8(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, float8 > && DstElems == 128) return v128float8(from);
#endif
#endif

#if __AIE_API_SMALLFP_SUPPORT__
if constexpr (std::is_same_v<DstT, float4 > && DstElems ==  16) return  v16float4(from);
if constexpr (std::is_same_v<DstT, float4 > && DstElems ==  32) return  v32float4(from);
if constexpr (std::is_same_v<DstT, float4 > && DstElems ==  64) return  v64float4(from);
if constexpr (std::is_same_v<DstT, float4 > && DstElems == 128) return v128float4(from);
if constexpr (std::is_same_v<DstT, float4 > && DstElems == 256) return v256float4(from);

if constexpr (std::is_same_v<DstT, float6 > && DstElems ==  16) return  v16float6(from);
if constexpr (std::is_same_v<DstT, float6 > && DstElems ==  32) return  v32float6(from);
if constexpr (std::is_same_v<DstT, float6 > && DstElems ==  64) return  v64float6(from);
if constexpr (std::is_same_v<DstT, float6 > && DstElems == 128) return v128float6(from);
#endif

#if __AIE_API_BF8_SUPPORT__
    if constexpr (std::is_same_v<DstT, bfloat8> && DstElems ==  16) return  v16bfloat8(from);
    if constexpr (std::is_same_v<DstT, bfloat8> && DstElems ==  32) return  v32bfloat8(from);
    if constexpr (std::is_same_v<DstT, bfloat8> && DstElems ==  64) return  v64bfloat8(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, bfloat8> && DstElems == 128) return v128bfloat8(from);
#endif
#endif

#if __AIE_API_FP16_SUPPORT__
    if constexpr (std::is_same_v<DstT, float16> && DstElems ==  8) return  v8float16(from);
    if constexpr (std::is_same_v<DstT, float16> && DstElems == 16) return v16float16(from);
    if constexpr (std::is_same_v<DstT, float16> && DstElems == 32) return v32float16(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, float16> && DstElems == 64) return v64float16(from);
#endif
#endif

#if __AIE_API_FP32_EMULATION__ || __AIE_API_FP32_SUPPORT__
#if !__AIE_API_CFP_TO_FP_CONVERSIONS__
    if constexpr (std::is_same_v<DstT, float> && DstElems ==  4) return v4float(v4int32(from));
    if constexpr (std::is_same_v<DstT, float> && DstElems ==  8) return v8float(v8int32(from));
#else
    if constexpr (std::is_same_v<DstT, float> && DstElems ==  4) return v4float(from);
    if constexpr (std::is_same_v<DstT, float> && DstElems ==  8) return v8float(from);
#endif
    if constexpr (std::is_same_v<DstT, float> && DstElems == 16) return v16float(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, float> && DstElems == 32) return v32float(from);
#endif
#endif

#if __AIE_API_COMPLEX_FP32_EMULATION__
#if __AIE_API_CBF16_SUPPORT__
    if constexpr (std::is_same_v<DstT, cbfloat16> && DstElems ==  4) return  v4cbfloat16(from);
    if constexpr (std::is_same_v<DstT, cbfloat16> && DstElems ==  8) return  v8cbfloat16(from);
    if constexpr (std::is_same_v<DstT, cbfloat16> && DstElems == 16) return v16cbfloat16(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, cbfloat16> && DstElems == 32) return v32cbfloat16(from);
#endif
#endif

#if !__AIE_API_CFP_TO_FP_CONVERSIONS__
    if constexpr (std::is_same_v<DstT, cfloat> && DstElems ==  2) return v2cfloat(v4int32(from));
    if constexpr (std::is_same_v<DstT, cfloat> && DstElems ==  4) return v4cfloat(v8int32(from));
#else
    if constexpr (std::is_same_v<DstT, cfloat> && DstElems ==  2) return v2cfloat(from);
    if constexpr (std::is_same_v<DstT, cfloat> && DstElems ==  4) return v4cfloat(from);
#endif
    if constexpr (std::is_same_v<DstT, cfloat> && DstElems ==  8) return v8cfloat(from);
#if __AIE_API_1024B_VECTOR_BACKEND__
    if constexpr (std::is_same_v<DstT, cfloat> && DstElems == 16) return v16cfloat(from);
#endif
#endif

#if __AIE_API_SMALLINT_SUPPORT__
    if constexpr (std::is_same_v<DstT,  int1> && DstElems ==  128) return  v128int1(from);
    if constexpr (std::is_same_v<DstT,  int1> && DstElems ==  256) return  v256int1(from);
    if constexpr (std::is_same_v<DstT,  int1> && DstElems ==  512) return  v512int1(from);
    if constexpr (std::is_same_v<DstT,  int1> && DstElems == 1024) return v1024int1(from);
    if constexpr (std::is_same_v<DstT, uint1> && DstElems ==  128) return  v128uint1(from);
    if constexpr (std::is_same_v<DstT, uint1> && DstElems ==  256) return  v256uint1(from);
    if constexpr (std::is_same_v<DstT, uint1> && DstElems ==  512) return  v512uint1(from);
    if constexpr (std::is_same_v<DstT, uint1> && DstElems == 1024) return v1024uint1(from);

    if constexpr (std::is_same_v<DstT,  int2> && DstElems ==  64) return v64int2(from);
    if constexpr (std::is_same_v<DstT,  int2> && DstElems == 128) return v128int2(from);
    if constexpr (std::is_same_v<DstT,  int2> && DstElems == 256) return v256int2(from);
    if constexpr (std::is_same_v<DstT,  int2> && DstElems == 512) return v512int2(from);
    if constexpr (std::is_same_v<DstT, uint2> && DstElems ==  64) return v64uint2(from);
    if constexpr (std::is_same_v<DstT, uint2> && DstElems == 128) return v128uint2(from);
    if constexpr (std::is_same_v<DstT, uint2> && DstElems == 256) return v256uint2(from);
    if constexpr (std::is_same_v<DstT, uint2> && DstElems == 512) return v512uint2(from);
#endif
    }
}

/**
 * Provides compile time access to the vector element type resulting from vector<T>::unpack operation.
 */
template <typename T>
struct unpacked_type {
    using type = utils::get_next_integer_type_t<T>;
};

/** Helper type alias for unpacked_type<T> */
template <typename T>
using unpacked_type_t = typename unpacked_type<T>::type;

/**
 * Provides compile time access to the vector element type resulting from vector<T>::pack operation.
 */
template <typename T>
struct packed_type {
    using type = utils::get_prev_integer_type_t<T>;
};

/** Helper type alias for packed_type<T> */
template <typename T>
using packed_type_t = typename packed_type<T>::type;

static consteval bool valid_unpack_bits(unsigned source_bits, unsigned target_bits)
{
    auto has_value = [](unsigned value, std::initializer_list<unsigned> values) {
        return std::find(values.begin(), values.end(), value) != values.end();
    };

    unsigned unpack_ratio = target_bits / source_bits;
    bool use_upshift = target_bits == 32;
    bool tiny_int = source_bits < 4;

    return (use_upshift && has_value(unpack_ratio, {2, 4}))
        || (tiny_int && has_value(target_bits, {4, 8}))
        || (unpack_ratio == 2);
}

/**
 * Architecture-specific implementation of the vector data type
 *
 * @tparam T Type of the elements contained in the vector.
 * @tparam Elems Number of elements in the vector.
 */
template <typename T, unsigned Elems>
class vector_base;

template <typename T, unsigned... Es>
vector_base<T, (Es + ...)> concat_helper(const vector_base<T, Es>&... vs);

template <typename T, unsigned Elems>
class vector_base
{
private:
    template <typename T2, unsigned E2> friend class vector_base;

    using vector_storage_type = vector_storage<T, Elems>;

    // Number of elements/bits that are used by the core instructions
    static constexpr unsigned native_elems      = native_vector_length_v<T>;
    static constexpr unsigned native_bits       = native_vector_bits::value;

    // Number of instrinsic vectors used when 'Elems' parameter is large
    static constexpr unsigned num_chunks      = utils::num_elems_v<typename vector_storage_type::type>;
    static constexpr unsigned elems_per_chunk = Elems / num_chunks;
    static constexpr bool is_compound_storage = num_chunks > 1;

    // Maximum number of elements/bits supported by instrinsic vector types
    static constexpr unsigned max_intrinsic_elems = max_intrinsic_vector_elems<T>::value;
    static constexpr unsigned max_intrinsic_bits  = max_intrinsic_vector_bits::value;

public:
    using        derived_type = vector<T, Elems>;
    using         native_type = native_vector_type_t<T, Elems>;
    using          value_type = T;
    using           storage_t = typename vector_storage_type::type;

    static constexpr unsigned type_bits()
    {
        return type_bits_v<T>;
    }

    static constexpr unsigned size()
    {
        return Elems;
    }

    static constexpr unsigned bits()
    {
        return type_bits() * Elems;
    }

    static constexpr bool is_signed()
    {
        return is_signed_v<T>;
    }

    static constexpr bool is_complex()
    {
        return is_complex_v<T>;
    }

    static constexpr bool is_real()
    {
        return !is_complex();
    }

    static constexpr bool is_integral()
    {
        return is_integral_v<T>;
    }

    static constexpr bool is_floating_point()
    {
        return is_floating_point_v<T>;
    }

    __aie_inline
    vector_base() :
        data(vector_storage_type::undef())
    {
    }

    __aie_inline
    vector_base(storage_t data) :
        data(data)
    {
        // Input is taken by value to avoid losing chess_storage qualifiers
    }

    /**
     * Construct from internal types. This is a special case for 1024b internal vector types, which need to be broken
     * into two 512b vectors
     *
     * @param v Data used to construct the vector from
     */
    __aie_inline
    vector_base(const native_type &v)
        requires(bits() == 1024 && !std::is_same_v<native_type, storage_t>)
    {
        data[0] = vector_extract<Elems / 2>(v, 0);
        data[1] = vector_extract<Elems / 2>(v, 1);
    }

    template <typename... Values>
    __aie_inline
    explicit vector_base(value_type v, const Values &... values) :
        data(vector_storage_type::undef())
    {
        constexpr unsigned num_params = sizeof...(values) + 1;

        if constexpr (type_bits() == 4) {
            //shiftr_elem only works for 512b size
            if constexpr (bits() > native_bits) {
                const auto t = std::make_tuple(v, values...);

                utils::unroll_times<std::max(1u, num_params / native_elems)>([&]<unsigned Idx>(std::integral_constant<unsigned, Idx>) __aie_inline {
                    using next_type = utils::get_next_integer_type_t<T>;
                    constexpr unsigned next_native_elems = native_vector_length_v<next_type>;

                    constexpr unsigned Start1    = Idx * native_elems;
                    constexpr unsigned TotalSize = std::min(native_elems, num_params - (Idx * native_elems));
                    constexpr unsigned Size1     = std::min(next_native_elems, TotalSize);

                    vector_base<next_type, next_native_elems> tmp1, tmp2;
                    tmp1 = init_from_values<Start1, Size1, 0>(tmp1, t);
                    if constexpr (TotalSize > Size1) {
                        constexpr unsigned Start2 = Start1 + Size1;
                        constexpr unsigned Size2  = TotalSize - Size1;
                        tmp2 = init_from_values<Start2, Size2, 0>(tmp2, t);
                    }
                    insert(Idx, ::concat(tmp1.pack(), tmp2.pack()));
                });
            }
            else {
                vector_base<utils::get_next_integer_type_t<T>, Elems> tmp(v, values...);
                data = tmp.pack();
            }
        }
        else if constexpr (bits() > native_bits) {
            const auto t = std::make_tuple(v, values...);

            utils::unroll_times<std::max(1u, num_params / native_elems)>([&]<unsigned Idx>(std::integral_constant<unsigned, Idx>) __aie_inline {
                constexpr unsigned Start = Idx * native_elems;
                constexpr unsigned Size  = std::min(native_elems, num_params - (Idx * native_elems));
                insert(Idx, init_from_values<Start, Size, 0>(extract<native_elems>(Idx), t));
            });
        }
        else {
            constexpr unsigned v512_elems = 512 / type_bits();
            vector_base<value_type, v512_elems> tmp;

            tmp.data = init_from_values(tmp.data, v, values...);

            data = tmp.template extract<Elems>(0).data;
        }
    }

    template <typename DstT>
    __aie_inline
    auto cast_to() const
    {
        using bits_ratio = std::ratio<type_bits(), type_bits_v<DstT>>;
        using elems_ratio = std::ratio_multiply<std::ratio<Elems, 1>, bits_ratio>;
        static_assert(elems_ratio::den == 1, "Vector cannot be represented in dest type");

        constexpr unsigned result_elems = elems_ratio::num;

        const vector_base<DstT, result_elems> ret = vector_cast_helper<DstT, result_elems>(data);
        return ret;
    }

    __aie_inline
    vector_base &push(value_type v)
    {
        if constexpr (type_bits() < 8) {
            *this = unpack().push(v).pack();
        }
        else {
            if constexpr (bits() > 512) {
                using shuffle_up = shuffle_up_fill_bits_impl<type_bits(), T, native_elems>;

                constexpr unsigned num_chunks = Elems / native_elems;
                utils::unroll_for<unsigned, 1u, num_chunks>([&](unsigned i) __aie_inline {
                    unsigned chunk = num_chunks - i;

                    auto curr = extract<native_elems>(chunk);
                    auto fill = extract<native_elems>(chunk - 1);
                    insert(chunk, shuffle_up::run(curr, fill, 1));
                });
                insert(0, extract<native_elems>(0).push(v));
            }
            else if constexpr (bits() == 512) {
                data = ::shiftr_elem(data, v);
            }
            else if constexpr (bits() < 512) {
                data = vector_extract<size()>(::shiftr_elem(grow<native_elems>(), v), 0);
            }
        }

        return *this;
    }

    template <unsigned ElemsOut>
    __aie_inline
    vector_base<T, ElemsOut> grow(unsigned idx = 0) const
    {
        constexpr unsigned output_bits  = type_bits() * ElemsOut;
        constexpr unsigned growth_ratio = ElemsOut / Elems;
        static_assert(output_bits >= bits());
        static_assert(utils::is_powerof2(output_bits));

        vector_base<T, ElemsOut> ret;

        constexpr unsigned in_chunks  = num_chunks;
        constexpr unsigned out_chunks = ret.num_chunks;
        if constexpr (growth_ratio == 1) {
            ret = data;
        }
        #if __AIE_API_1024B_VECTOR_BACKEND__
        //no 128->1024b vector_set intrinsic, step through 256b first
        else if constexpr (bits() == 128 && output_bits >= 1024){
            vector_base<T, Elems*2> tmp = vector_set<value_type, Elems*2>::run(data, idx % 2);
            ret = tmp.template grow<ElemsOut>(idx / 2);
        }
        #endif
        else if constexpr (in_chunks == 1 && out_chunks == 1) {
            ret = vector_set<value_type, ElemsOut>::run(data, idx);
        }
        else if constexpr (in_chunks == 1 && out_chunks > 1) {
            constexpr unsigned to_subvec_ratio = max_intrinsic_elems / Elems;
            // Other elements are default initialized to undef() already
            if constexpr (to_subvec_ratio == 1)
                ret.data[idx / to_subvec_ratio] = data;
            else
                ret.data[idx / to_subvec_ratio] = vector_set<value_type, max_intrinsic_elems>::run(data, idx % to_subvec_ratio);
        }
        else {
            // Other elements are default initialized to undef() already
            utils::unroll_times<in_chunks>([&](unsigned elem) __aie_inline {
                ret.data[idx * in_chunks + elem] = data[elem];
            });
        }

        return ret;
    }

    /**
     * Returns a copy of the current vector in a larger vector. The contents of the vector are replicated as many
     * times as required to fill the output vector
     *
     * @tparam ElemsOut Size of the output vector.
     */
    template <unsigned ElemsOut>
    __aie_inline
    constexpr vector_base<T, ElemsOut> grow_replicate() const
    {
        constexpr unsigned output_bits  = type_bits() * ElemsOut;
        constexpr unsigned growth_ratio = ElemsOut / Elems;

        static_assert(output_bits >= bits());
        static_assert(output_bits >= 128 && utils::is_powerof2(output_bits));

        if constexpr (growth_ratio == 1) {
            return *this;
        }
        else if constexpr (bits() == 128) {
#if __AIE_ARCH__ == 20
            vector_base<T, Elems * 4> tmp;

            tmp = ::shuffle(this->grow<Elems * 4>(), this->grow<Elems * 4>(), T128_2x4_lo);

            if constexpr (growth_ratio == 2) {
                // Return is 256b
                return tmp.template extract<Elems * 2>(0);
            }
            else {
                // Return is 512b at least
                tmp = ::shuffle(tmp, tmp, T128_2x4_lo);

                return tmp.template grow_replicate<ElemsOut>();
            }
#elif __AIE_ARCH__ == 21 || __AIE_ARCH__ == 22 || __AIE_ARCH__ == 40 || __AIE_ARCH__ == 41 || __AIE_ARCH__ == 42
            vector_base<T, native_vector_length<T>::value> tmp;
            tmp = (typename decltype(tmp)::native_type)::broadcast_elem_128(this->cast_to<int32>().template grow<16>(), 0);

            if constexpr (growth_ratio == 2 || growth_ratio == 4) {
                return tmp.template extract<ElemsOut>(0);
            }
            else {
                return tmp.template grow_replicate<ElemsOut>();
            }
#endif
        }
        else if constexpr (bits() == 256) {
            vector_base<T, Elems * 2> tmp;

            tmp.data = ::shuffle(this->grow<Elems * 2>(), this->grow<Elems * 2>(), T256_2x2_lo);

            return tmp.template grow_replicate<ElemsOut>();
        }
        else if constexpr (bits() < max_intrinsic_bits) {
            return concat_helper(*this, *this).template grow_replicate<ElemsOut>();
        }
        else {
            vector_base<T, ElemsOut> ret;

            utils::unroll_times<growth_ratio>([&](unsigned idx) __aie_inline {
                ret.template insert<Elems>(idx, *this);
            });

            return ret;
        }
    }

    __aie_inline
    void set(value_type v, unsigned idx)
    {
        REQUIRES_MSG(idx < Elems, "idx needs to be a valid element index");

#if __AIE_API_SMALLINT_SUPPORT__
        if constexpr (utils::is_one_of_v<T, int1, uint1, int2, uint2>) {
            constexpr unsigned subbyte_elems = 8u / type_bits_v<T>;
            const unsigned subvec_idx = idx / elems_per_chunk;
            const unsigned local_idx  = idx % elems_per_chunk;

            auto tmp_vec = extract<elems_per_chunk>(subvec_idx).template cast_to<uint8>();

            //FIXME: Extract single vector here to work with
            constexpr uint8 mask = type_bits_v<T> == 2 ? 3u : 1u;
            uint8 tmp  = tmp_vec.get(local_idx / subbyte_elems) & ~(mask << ((local_idx % subbyte_elems) * type_bits_v<T>));
                  tmp |= ((uint8(v) & mask) << ((local_idx % subbyte_elems) * type_bits_v<T>));
            tmp_vec.set(tmp, local_idx / subbyte_elems);

            insert(subvec_idx, tmp_vec.template cast_to<T>());
        }
        else
#endif
        if constexpr (utils::is_one_of_v<T, int4, uint4>) {
            if constexpr (size() <= 64) {
                using next_int = utils::get_next_integer_type_t<T>;
                vector_base<next_int, size()> tmp_vec = unpack();
                tmp_vec.set(v, idx);

                *this = tmp_vec.pack();
            }
            else if constexpr (size() == 128) {
                const bool odd = idx % 2;
                // Use unsigned integer types regardless of T, avoiding sign extensions
                const uint8 w = __builtin_bit_cast(uint4, v);

                auto tmp_vec = cast_to<uint8>();
                auto tmp = tmp_vec.get(idx / 2);

                tmp = odd? (tmp & 0x0f) | (w << 4) :
                           (tmp & 0xf0) | (w & 0x0f);

                tmp_vec.set(tmp, idx / 2);

                *this = tmp_vec.template cast_to<T>();
            }
            else {
                auto tmp_vec = extract<native_elems>(idx / native_elems);

                tmp_vec.set(v, (idx % native_elems));

                insert(idx / native_elems, tmp_vec.template cast_to<T>());
            }
        }
        else {
            if constexpr (bits() < 512) {
                auto tmp_vec = grow<native_elems>();
                tmp_vec.set(v, idx);
                data = tmp_vec.template extract<size()>(0);
            }
            else if constexpr (bits() == 512) {
                data = vector_elem_insert<T, Elems>::run(data, idx, v);
            }
            else if constexpr (bits() >= 1024) {
                unsigned     i = idx / native_elems;
                unsigned sub_i = idx % native_elems;

                auto tmp_vec = extract<native_elems>(i);
                tmp_vec.set(v, sub_i);

                insert(i, tmp_vec);
            }
        }
    }

    __aie_inline
    value_type get(unsigned idx) const
    {
        REQUIRES_MSG(idx < Elems, "idx needs to be a valid element index");

        if constexpr (utils::is_one_of_v<T,
#if __AIE_API_SMALLINT_SUPPORT__
                                         int1, uint1, int2, uint2,
#endif
                                         int4, uint4>) {
            constexpr unsigned native_unpack_dst_bits = (__AIE_ARCH__ == 40 || __AIE_ARCH__ == 42) ? 1024 : 512;
            constexpr unsigned native_unpack_elems    = native_unpack_dst_bits / 8u; // unpack to 8b

            if constexpr (size() <= native_unpack_elems) {
                return unpack().get(idx);
            }
            else if constexpr (bits() <= 1024) {
                vector_base<utils::get_next_integer_type_t<T>, native_unpack_elems> tmp_vec;

#if __AIE_API_SMALLINT_SUPPORT__
                if constexpr  (utils::is_one_of_v<T, int1, uint1, int2, uint2>) {
                    tmp_vec = this->extract<native_unpack_elems>(idx / native_unpack_elems).unpack();
                }
                else
#endif
                {
                    // Unpack 256b subvector if index known at compile time. Otherwise use shift to get the right subvector
                    if (chess_const(idx)) {
                        tmp_vec = this->extract<native_unpack_elems>(idx / native_unpack_elems).unpack();
                    }
                    else {
                        if constexpr (bits() == 512) {
                            const vector<T, Elems> tmp = ::shift_bytes(data, vector_base(), 32 * (idx / 64));
                            tmp_vec = tmp.template extract<native_unpack_elems>(0).unpack();
                        }
                        else if constexpr (bits() == 1024) {
                            const vector<T, Elems / 2> tmp = ::shift_bytes(extract<native_elems>(0), extract<native_elems>(1), 64 * (idx / 128));
                            return (T)tmp.unpack().get(idx % 128);
                        }
                    }
                }

                return (T)tmp_vec.get(idx % native_unpack_elems);
            }
            else {
                return (T)vector(extract<native_unpack_elems>(idx / native_unpack_elems)).unpack().get(idx % native_unpack_elems);
            }
        }
        else {
            if constexpr (bits() == 128) {
                return ::extract_elem(vector_set<value_type, size() * 4>::run(data, 0), idx);
            }
            else if constexpr (bits() == 256) {
                return ::extract_elem(vector_set<value_type, size() * 2>::run(data, 0), idx);
            }
            else if constexpr (bits() == 512) {
                return ::extract_elem(data, idx);
            }
            else if constexpr (bits() == 1024 && max_intrinsic_bits == 512) {
                // Get 512b subvector if index known at compile time. Otherwise use shift to get the right subvector
                if (chess_manifest(idx < size() / 2))
                    return ::extract_elem(data[0], idx);
                else if (chess_manifest(idx >= size() / 2))
                    return ::extract_elem(data[1], idx - size() / 2);
                else {
                    const vector<T, Elems / 2> tmp = ::shift_bytes(data[0], data[1], idx * sizeof(T));
                    return tmp.get(0);
                }
            }
            else {
                constexpr unsigned n = native_vector_length<T>::value;
                return ::extract_elem(extract<native_elems>(idx / n), idx % n);
            }
        }
    }

    template <typename... SubVectors>
    __aie_inline
    vector_base &upd_all(SubVectors && ...subvectors)
    {
        constexpr unsigned num_subvectors       = sizeof...(subvectors);
        constexpr unsigned subvector_bits       = bits() / num_subvectors;
        constexpr unsigned subvector_elems      = size() / num_subvectors;
        constexpr unsigned chunk_elems          = size() / num_chunks;
        constexpr unsigned subvectors_per_chunk = chunk_elems / subvector_elems;

        static_assert(num_subvectors > 1);
        static_assert((std::is_base_of_v<vector_base<T, subvector_elems>, utils::remove_all_t<SubVectors>> && ...));
        static_assert(subvector_bits >= 128 && utils::is_powerof2(subvector_bits));

        const std::array arr = {std::forward<SubVectors>(subvectors)...};

        // TODO: check that calling upd_all on a vector with 4 chunks passing 2 subvectors of 2 chunks each
        // does not perform transitive copies
        if constexpr (num_chunks > 1 && chunk_elems > subvector_elems) {

            auto update_chunk = [&] <size_t... Is> (unsigned start, std::index_sequence<Is...>) __aie_inline {
                return concat_helper(arr[start + Is]...);
            };
            utils::unroll_times<num_chunks>([&] (unsigned c) __aie_inline {
                insert(c, update_chunk(c * subvectors_per_chunk,
                                       std::make_index_sequence<subvectors_per_chunk>()));
            });
        }
        else if constexpr (chunk_elems < subvector_elems) {
            constexpr unsigned chunks_per_subvector = subvector_elems / chunk_elems;

            utils::unroll_times<num_chunks>([&] (unsigned c) __aie_inline {
                const unsigned s = c / chunks_per_subvector;
                const unsigned s_chunk = c % chunks_per_subvector;
                insert(c, arr[s].template extract<chunk_elems>(s_chunk));
            });
        }
        else if constexpr (num_chunks > 1 && chunk_elems == subvector_elems) {
            utils::unroll_times<num_chunks>([&] (unsigned c) __aie_inline {
                data[c] = arr[c];
            });
        }
        else if constexpr (subvector_bits == 128) {
            // Since we create a whole new vector from 128b chunks, use shuffle_down to fill
            // the lowest bits from input chunks to the top of the result vector
            // Shuffle unit native bits may differ vector native bits
            constexpr unsigned native_elems = 512u / type_bits();
            constexpr unsigned num_chunks = std::max(1u, Elems / native_elems);
            constexpr unsigned subvectors_per_chunk = std::min(num_subvectors, native_elems / subvector_elems);
            using shuffle_down = shuffle_down_fill_bits_impl<type_bits(), T, native_elems>;

            auto in = arr.begin();
            utils::unroll_times<num_chunks>([&](unsigned c) __aie_inline {
                vector_base<T, native_elems> chunk;
                utils::unroll_for<unsigned, 1, subvectors_per_chunk>([&](unsigned i) {
                    chunk = shuffle_down::run(chunk, in->template grow<native_elems>(), subvector_elems);
                    ++in;
                });

                // The last shift needs to account for the difference between native_size and the chunks being added,
                // such that the first chunk always starts at the first lane even for 256b vectors.
                constexpr unsigned shift_gap = subvector_elems + native_elems - subvector_elems * subvectors_per_chunk;
                chunk = shuffle_down::run(chunk, in->template grow<native_elems>(), shift_gap);
                ++in;

                insert(c, chunk.template extract<std::min(Elems, native_elems)>(0));
            });
        }
        else if constexpr (num_subvectors == 8) {
            data = ::concat(::concat(arr[0], arr[1], arr[2], arr[3]),
                            ::concat(arr[4], arr[5], arr[6], arr[7]));
        }
        else {
            data = ::concat(std::forward<SubVectors>(subvectors)...);
        }

        return *this;
    }

    template <unsigned ElemsIn>
    __aie_inline
    vector_base &insert(unsigned idx, const vector_base<T, ElemsIn> &v)
    {
        REQUIRES_MSG(idx < Elems / ElemsIn, "idx needs to be a valid subvector index. Subvector indices split the vector into equal groups of the insert size, numbered from 0");

        insert_helper<ElemsIn>(idx, v);

        return *this;
    }

    template <typename U> requires (std::is_same_v<T, typename native_vector_traits<U>::value_type>)
    __aie_inline
    vector_base &insert(unsigned idx, const U &v)
    {
        constexpr unsigned elems_in = native_vector_traits<U>::size;

        return insert(idx, vector_base<T, elems_in>(v));
    }

    template <unsigned ElemsOut>
    __aie_inline
    vector_base<T, ElemsOut> extract(unsigned idx) const
    {
        REQUIRES_MSG(idx < Elems / ElemsOut, "idx needs to be a valid subvector index. Subvector indices split the vector into equal groups of the extract size, numbered from 0");

        return extract_helper<ElemsOut>(idx);
    }

    template <unsigned ElemsOut>
    __aie_inline
    vector_base<value_type, ElemsOut> grow_extract(unsigned idx) const
    {
        if constexpr (ElemsOut > Elems)
            return grow<ElemsOut>();
        else
            return extract<ElemsOut>(idx);
    }

    template <unsigned ElemsOut>
    __aie_inline
    auto split() const
    {
        constexpr unsigned output_bits = type_bits() * ElemsOut;

        static_assert(output_bits <= bits() && utils::is_powerof2(output_bits));

        if constexpr (output_bits == bits())
            return *this;
        else
            return split_helper<ElemsOut>(std::make_integer_sequence<unsigned, Elems / ElemsOut>{});
    }

    template <typename T2 = typename unpacked_type<T>::type>
        requires((utils::is_one_of_v<T2, int8, uint8, int16, uint16>
#if __AIE_ARCH__ == 40 || __AIE_ARCH__ == 42
                  || utils::is_one_of_v<T2, int32, uint32> // Can unpack using VUPS
#endif
#if __AIE_API_SMALLINT_SUPPORT__
                  || utils::is_one_of_v<int4, uint4>
#endif
                 ) && valid_unpack_bits(type_bits(), type_bits_v<T2>))
    __aie_inline
    auto unpack_sign(bool v_sign) const -> vector_base<T2, size()>
    {
        // The unpack intrinsics are selected by the type of their input, so they can only produce a result whose
        // signedness matches T. Extension is controlled by v_sign rather than by the element type, so a target of the
        // opposite signedness holds the same bits: unpack into the type the intrinsics provide and relabel it below.
        using impl_type = std::conditional_t<is_signed(), utils::make_signed_t<T2>, utils::make_unsigned_t<T2>>;

        using next_vector_type = vector_base<impl_type, size()>;
        constexpr unsigned next_chunks = utils::num_elems_v<typename next_vector_type::storage_t>;

        next_vector_type ret;

        constexpr auto unpack_fn = []() __aie_inline {
#if __AIE_ARCH__ == 40 || __AIE_ARCH__ == 42
            if      constexpr (std::is_same_v<impl_type,  int4>  && Elems == 128 && !std::is_same_v<T, int1>)
                                                                                 return [](auto v, bool sign) __aie_inline { return ::to_v128int4(v, sign);  };
            else if constexpr (std::is_same_v<impl_type, uint4>  && Elems == 128) return [](auto v, bool sign) __aie_inline { return ::to_v128uint4(v, sign); };
            else if constexpr (std::is_same_v<impl_type,  int4>  && Elems == 256) return [](auto v, bool sign) __aie_inline { return ::to_v256int4(v, sign);  };
            else if constexpr (std::is_same_v<impl_type, uint4>  && Elems == 256) return [](auto v, bool sign) __aie_inline { return ::to_v256uint4(v, sign); };
            else if constexpr (std::is_same_v<impl_type,  int8>  && Elems == 128) return [](auto v, bool sign) __aie_inline { return ::to_v128int8(v, sign);  };
            else if constexpr (std::is_same_v<impl_type, uint8>  && Elems == 128) return [](auto v, bool sign) __aie_inline { return ::to_v128uint8(v, sign); };
            else if constexpr (std::is_same_v<impl_type,  int16> && Elems ==  64) return [](auto v, bool sign) __aie_inline { return ::to_v64int16(v, sign);  };
            else if constexpr (std::is_same_v<impl_type, uint16> && Elems ==  64) return [](auto v, bool sign) __aie_inline { return ::to_v64uint16(v, sign); };
            else if constexpr (std::is_same_v<impl_type, int32>  && Elems ==  32) return [](auto v, bool sign) __aie_inline { return (v32int32)::to_v32acc32(v, 0, sign); };
            else if constexpr (std::is_same_v<impl_type, uint32> && Elems ==  32) return [](auto v, bool sign) __aie_inline { return (v32uint32)::to_v32acc32(v, 0, sign); };
            else
                return [](auto v, bool sign) __aie_inline {
                    return vector_base<T, Elems>(v).template grow<size() * 2>()
                                                   .template unpack_sign<impl_type>(sign)
                                                   .template extract<size()>(0);
                };
#else
            return [](auto v, bool sign) __aie_inline {
                if constexpr (bits() == 128)
                    return vector_base<impl_type, size() * 2>(::unpack(vector_base<T, Elems>(v).template grow<size() * 2>(), sign)).template extract<size()>(0);
                else
                    return ::unpack(v, sign);
            };
#endif
        }();

        if constexpr (next_chunks == 1) {
            ret = unpack_fn(data, v_sign);
        }
        else if constexpr (next_chunks > 1) {
            utils::unroll_times<next_chunks>([&](unsigned idx) __aie_inline {
                ret.insert(idx, this->template extract<Elems / next_chunks>(idx).template unpack_sign<impl_type>(v_sign));
            });
        }

        // No-op when the requested signedness is the one the intrinsics produce
        return ret.template cast_to<T2>();
    }

    template <typename T2 = typename unpacked_type<T>::type>
    auto unpack() const -> vector_base<T2, size()>
    {
        return unpack_sign<T2>(is_signed());
    }

    template <typename T2 = typename packed_type<T>::type>
        requires(utils::is_one_of_v<T2, int4, uint4, int8, uint8>
                && type_bits_v<T> / type_bits_v<T2> == 2)
    __aie_inline
    auto pack_sign(bool v_sign) const -> vector_base<T2, size()>
    {
        // As in unpack_sign: the pack intrinsics are selected by the type of their input, so they can only produce a
        // result whose signedness matches T. Saturation is controlled by v_sign rather than by the element type, so
        // pack into the type the intrinsics provide and relabel it below.
        using impl_type = std::conditional_t<is_signed(), utils::make_signed_t<T2>, utils::make_unsigned_t<T2>>;

        using prev_vector_type = vector_base<impl_type, size()>;

        prev_vector_type ret;

        if constexpr (bits() == 256) {
            ret = this->template grow<size() * 2>().template pack_sign<impl_type>(v_sign).template extract<size()>(0);
        }
        else if constexpr (num_chunks == 1) {
            ret = ::pack(data, v_sign);
        }
        else if constexpr (num_chunks > 1) {
            utils::unroll_times<num_chunks>([&](unsigned idx) __aie_inline {
                ret.insert(idx, this->template extract<Elems / num_chunks>(idx).template pack_sign<impl_type>(v_sign));
            });
        }

        // No-op when the requested signedness is the one the intrinsics produce
        return ret.template cast_to<T2>();
    }

    template <typename T2 = typename packed_type<T>::type>
        requires(utils::is_one_of_v<T2, int4, uint4, int8, uint8>
                && type_bits_v<T> / type_bits_v<T2> == 2)
    __aie_inline
    auto pack() const -> vector_base<T2, size()>
    {
        return pack_sign<T2>(is_signed());
    }

    template <aie_dm_resource Resource = aie_dm_resource::none, typename T2> requires(std::is_same_v<aie_dm_resource_remove_t<T2>, value_type>)
    __aie_inline
    void load(const T2 *ptr)
    {
        if constexpr (num_chunks > 1) {
            using native_type = native_vector_type_t<value_type, max_intrinsic_elems>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            utils::unroll_times<num_chunks>([&](unsigned idx) __aie_inline {
                data[idx] = ((const aliased_type *) ptr)[idx];
            });
        }
        else {
            using native_type = native_vector_type_t<value_type, Elems>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            data = *(const aliased_type *)ptr;
        }
    }

    template <aie_dm_resource Resource = aie_dm_resource::none, typename T2> requires(std::is_same_v<aie_dm_resource_remove_t<T2>, value_type>)
    __aie_inline
    void store(T2 *ptr) const
    {
        if constexpr (num_chunks > 1) {
            using native_type = native_vector_type_t<value_type, max_intrinsic_elems>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            utils::unroll_times<num_chunks>([&](unsigned idx) __aie_inline {
                ((aliased_type *)ptr)[idx] = data[idx];
            });
        }
        else {
            using native_type = native_vector_type_t<value_type, Elems>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            *(aliased_type *)ptr = data;
        }
    }

    template <aie_dm_resource Resource = aie_dm_resource::none, typename T2>
        requires(std::is_same_v<aie_dm_resource_remove_t<T2>, value_type>)
    __aie_inline
    void load_unaligned(const T2 *ptr, unsigned aligned_elems)
    {
        static_assert(bits() <= 1024, "Unsupported for large vectors. See CRVO-10890");

        [[maybe_unused]]
        constexpr unsigned subbyte_elems = type_bits() == 4 ? 2 : 1;
        const unsigned aligned_bits = aligned_elems * type_bits();

        constexpr unsigned required_alignment = vector_ldst_align<T, Elems>::value * 8;

        if (chess_manifest(aligned_bits >= required_alignment)) {
            load<Resource>(ptr);
        }
        else if constexpr (bits() == 128) {
            using native_type = native_vector_type_t<value_type, Elems * 2>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            const unsigned frac = uintptr_t(ptr) & 31;

            aliased_type *tmp_ptr = (aliased_type *)utils::floor_ptr<Elems * 2>(ptr);

            vector_base<value_type, Elems * 4> tmp;

            tmp = vector_set<value_type, Elems * 4>::run(*tmp_ptr++, 0);
            if (!chess_manifest(frac <= 16))
                tmp.template insert<Elems * 2>(1, *tmp_ptr);

            tmp = ::shift_bytes(tmp, vector_base<value_type, Elems * 4>(), frac);

            data = tmp.template extract<Elems>(0);
        }
        else if constexpr (bits() == 256) {
            using native_type = native_vector_type_t<value_type, Elems>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            const unsigned frac = uintptr_t(ptr) & 31;

            aliased_type *tmp_ptr = (aliased_type *)utils::floor_ptr<Elems>(ptr);

            vector_base<value_type, Elems * 2> tmp;

            tmp = vector_set<value_type, Elems * 2>::run(*tmp_ptr++, 0);
            tmp.template insert<Elems>(1, *tmp_ptr);

            tmp = ::shift_bytes(tmp, vector_base<value_type, Elems * 2>(), frac);

            data = tmp.template extract<Elems>(0);
        }
#if __AIE_ARCH__ == 20
        else if constexpr (bits() == 512) {
            using native_type = native_vector_type_t<value_type, Elems / 2>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            const unsigned frac = uintptr_t(ptr) & 31;

            ptr = utils::floor_ptr<Elems / 2>(ptr);

            vector_base<value_type, Elems> tmp1, tmp2;

            tmp1 = vector_set<value_type, Elems>::run(*(aliased_type *)ptr, 0); ptr += Elems / 2 / subbyte_elems;
            tmp1.template insert<Elems / 2>(1, *(aliased_type *)ptr);           ptr += Elems / 2 / subbyte_elems;

            tmp2 = vector_set<value_type, Elems>::run(*(aliased_type *)ptr, 0);

            data = ::shift_bytes(tmp1, tmp2, frac);
        }
        else if constexpr (bits() == 1024) {
            using native_type = native_vector_type_t<value_type, Elems / 4>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            const unsigned frac = uintptr_t(ptr) & 31;

            ptr = utils::floor_ptr<Elems / 4>(ptr);

            vector_base<value_type, Elems / 2> tmp1, tmp2;

            tmp1 = vector_set<value_type, Elems / 2>::run(*(aliased_type *)ptr, 0); ptr += Elems / 4 / subbyte_elems;
            tmp1.template insert<Elems / 4>(1, *(aliased_type *)ptr);               ptr += Elems / 4 / subbyte_elems;

            tmp2 = vector_set<value_type, Elems / 2>::run(*(aliased_type *)ptr, 0); ptr += Elems / 4 / subbyte_elems;

            // Only supports 1k vectors.
            // TODO: Extend this to work with arbitrary vector sizes (CRVO-10890)
            insert(0, ::shift_bytes(tmp1, tmp2, frac));

            tmp2.template insert<Elems / 4>(1, *(aliased_type *)ptr);               ptr += Elems / 4 / subbyte_elems;

            tmp1 = vector_set<value_type, Elems / 2>::run(*(aliased_type *)ptr, 0);

            insert(1, ::shift_bytes(tmp2, tmp1, frac));
        }
#else
        else if constexpr (bits() == 512) {
            using native_type = native_vector_type_t<value_type, Elems>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            const unsigned frac = uintptr_t(ptr) & 63;

            aliased_type *tmp_ptr = (aliased_type *)utils::floor_ptr<Elems>(ptr);

            vector_base<value_type, Elems> tmp1, tmp2;

            tmp1 = *tmp_ptr++;
            tmp2 = *tmp_ptr;

            data = ::shift_bytes(tmp1, tmp2, frac);
        }
        else if constexpr (bits() == 1024) {
            using native_type = native_vector_type_t<value_type, Elems / 2>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            const unsigned frac = uintptr_t(ptr) & 63;

            aliased_type *tmp_ptr = (aliased_type *)utils::floor_ptr<Elems / 2>(ptr);

            vector_base<value_type, Elems / 2> tmp1, tmp2;

            tmp1 = *tmp_ptr++;
            tmp2 = *tmp_ptr++;

            // Only supports 1k vectors.
            // TODO: Extend this to work with arbitrary vector sizes (CRVO-10890)
            insert(0, ::shift_bytes(tmp1, tmp2, frac));

            tmp1 = *tmp_ptr;

            insert(1, ::shift_bytes(tmp2, tmp1, frac));
        }
#endif
    }

    template <aie_dm_resource Resource = aie_dm_resource::none, typename T2> requires(std::is_same_v<aie_dm_resource_remove_t<T2>, value_type>)
    __aie_inline
    void store_unaligned(T2 *ptr, unsigned aligned_elems) const
    {
        [[maybe_unused]]
        constexpr unsigned subbyte_elems = type_bits() == 4 ? 2 : 1;
        const unsigned aligned_bits = aligned_elems * type_bits();

        constexpr unsigned required_alignment = vector_ldst_align<T, Elems>::value * 8;

        if (chess_manifest(aligned_bits >= required_alignment)) {
            store<Resource>(ptr);
        }
#if __AIE_ARCH__ == 20 || __AIE_ARCH__ == 21 || __AIE_ARCH__ == 22
        else if constexpr (bits() == 128 || bits() == 256) {
            constexpr unsigned vector_native_bytes = bits() / 8;
            constexpr unsigned    mem_native_bytes = 256 / 8;
            using  native_type = native_vector_type_t<int8, mem_native_bytes>;
            using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<native_type, aie_dm_resource_get_v<T2>>>;

            vector_base<int8, vector_native_bytes> vec = this->cast_to<int8>();

            const unsigned frac = uintptr_t(ptr) & (mem_native_bytes - 1);
            ptr = utils::floor_ptr<mem_native_bytes / sizeof(T2)>(ptr);

            aliased_type *native_ptr = (aliased_type *)ptr;

            uint64_t            m = ((1ULL << vector_native_bytes) - 1) << frac;
            vector_base<int8, 64>    x = ::shift_bytes(::undef_v64int8(), ::set_v64int8(0, vec), 64 - frac);
            vector_base<int8, 64>    y = ::set_v64int8(0, native_ptr[0]);
            y = ::insert(y, 1, native_ptr[1]);
            y = ::sel(y, x, m);

            native_ptr[0] = y.extract<mem_native_bytes>(0);
            native_ptr[1] = y.extract<mem_native_bytes>(1);
        }
        else if constexpr (bits() >= 512) {
            // Reuse 256b implementation for simplicity at the cost of additional loads
            //
            // TODO: provide custom implementation for 1024b
            constexpr unsigned elems_per_store = 256u / type_bits_v<T2>;
            constexpr unsigned num_stores      = Elems / elems_per_store;

            utils::unroll_times<num_stores>([&](unsigned idx) __aie_inline {
                this->template extract<elems_per_store>(idx)
                     .template store_unaligned<Resource, T2>(ptr + idx * elems_per_store / subbyte_elems, aligned_elems);
            });
        }
#else
#if __AIE_API_CINT_SUPPORT__
        //FIXME CRVO-11785: Workaround for AIE4
        else if (type_bits() >= 64 || chess_manifest(aligned_bits >= 64))
            store_unaligned_scalar<cint32, Resource>(ptr);
#endif
        else if (type_bits() >= 32 || chess_manifest(aligned_bits >= 32))
            store_unaligned_scalar<int32, Resource>(ptr);
        else if (type_bits() >= 16 || chess_manifest(aligned_bits >= 16))
            store_unaligned_scalar<int16, Resource>(ptr);
        else
            store_unaligned_scalar<int8, Resource>(ptr);
#endif
    }

    __aie_inline
    native_type to_native() const requires (bits() <= 1024)
    {
        // TODO: verify performance of the ::concat approach
        if constexpr (utils::num_elems_v<vector_storage_t<T, Elems>> == 2)
            return ::concat(data[0], data[1]);
        else
            return data;
    }

    __aie_inline
    operator native_type() const requires (bits() <= 1024)
    {
        return to_native();
    }

private:
    template <typename Data, typename... Values>
    __aie_inline
    Data init_from_values(Data d, const value_type &v, const Values &... values)
    {
        if constexpr (sizeof...(values) > 0)
            d = init_from_values(d, values...);

        return ::shiftr_elem(d, v);
    }

    template <unsigned Offset, unsigned Size, unsigned Index, typename Data, typename ValuesTuple>
    __aie_inline
    Data init_from_values(Data d, const ValuesTuple &values)
    {
        if constexpr ((Index + 1) < Size) {
            d = init_from_values<Offset, Size, Index + 1>(d, values);
        }

        return ::shiftr_elem(d, std::get<Offset + Index>(values));
    }

    template <unsigned ElemsOut, unsigned... Indices>
    __aie_inline
    std::array<vector_base<T, ElemsOut>, Elems/ElemsOut> split_helper(std::integer_sequence<unsigned, Indices...> &&) const
    {
        return {extract<ElemsOut>(Indices)...};
    }

    template <unsigned Elems2>
    __aie_inline
    void insert_helper(unsigned idx, const vector_base<T, Elems2> &v)
    {
        constexpr unsigned input_bits = type_bits() * Elems2;

        static_assert(input_bits <= bits());
        static_assert(input_bits >= 128 && utils::is_powerof2(input_bits));

        if constexpr (input_bits == bits()) {
            data = v.data;
            return;
        }
#if __AIE_API_1024B_VECTOR_BACKEND__
        else if constexpr (input_bits == 128) {
                constexpr unsigned max_chunk_size = 512 / type_bits();
                constexpr unsigned chunk_lanes = std::min(Elems, max_chunk_size);

                vector_base<int32, 16> v_self, v_in;
                v_self = cast_to<int32>().template grow_extract<16>(idx / 4);
                v_in   = v.template cast_to<int32>().template grow<16>();

                constexpr unsigned mask_elems = 4;
                const     unsigned mask       = 0b1111 << (mask_elems * (idx % 4));

                if (!chess_manifest(idx % 4 == 0)) {
                    v_in = ::shift_bytes(v_in, v_in, 64 - 16 * (idx % 4));
                }
                v_self = ::sel(v_self, v_in, mask);
                insert(idx / 4, v_self.template cast_to<value_type>().template extract<chunk_lanes>(0));
        }
#endif // no 128b insert to 1024b types
        else if constexpr (bits() > max_intrinsic_bits) {
            if constexpr (input_bits > max_intrinsic_bits) {
                constexpr unsigned chunks = Elems2 / max_intrinsic_elems;

                utils::unroll_times<chunks>([&](unsigned j) __aie_inline {
                    data[(chunks * idx) + j] = v.data[j];
                });
            }
            else if constexpr (input_bits < max_intrinsic_bits) {
                constexpr unsigned data_ratio = max_intrinsic_bits / input_bits;
                data[idx / data_ratio] = ::insert(data[idx / data_ratio], idx % data_ratio, v);
            }
            else {
                data[idx] = v;
            }
        }
        else {
            data = ::insert(data, idx, v);
        }
    }

    template <unsigned N>
    __aie_inline
    vector_base<value_type, N> extract_helper(unsigned idx) const
    {
        constexpr unsigned output_bits = internal_type_bits_v<T> * N;
        constexpr unsigned input_bits = internal_type_bits_v<T> * Elems;

        static_assert(output_bits <= input_bits);
        static_assert(output_bits >= 128 && utils::is_powerof2(output_bits));

        if constexpr (output_bits == input_bits) {
            return *this;
        }
        else {
            if constexpr (input_bits > max_intrinsic_bits) {
                if constexpr (output_bits > max_intrinsic_bits) {
                    constexpr unsigned chunks = N / max_intrinsic_elems;

                    vector_base<value_type, N> ret;

                    utils::unroll_times<chunks>([&](unsigned j) __aie_inline {
                        ret.data[j] = data[(chunks * idx) + j];
                    });

                    return ret;
                }
                else if constexpr (output_bits < max_intrinsic_bits){
                    constexpr unsigned data_ratio = max_intrinsic_bits / output_bits;
                    if constexpr (data_ratio == 8){ // no 128b extract from 1024b vector, first extract 512b sub-vector
                        vector_base<T,native_elems> tmp = extract<native_elems>(idx / (native_bits / output_bits));
                        return tmp.template extract<N>(idx % (native_bits / output_bits));
                    }
                    else{
                        return vector_extract<N>(data[idx / data_ratio], idx % data_ratio);
                    }
                }
                else{
                    return data[idx];
                }
            }
            else{
                constexpr unsigned data_ratio = input_bits / output_bits;
                if constexpr (data_ratio == 8){ // no 128b extract from 1024b vector, first extract 512b sub-vector
                    vector_base<T,native_elems> tmp = extract<native_elems>(idx / (native_bits / output_bits));
                    return tmp.template extract<N>(idx % (native_bits / output_bits));
                }
                else{
                    return vector_extract<N>(data, idx);
                }
            }
        }
    }

    template <typename ScalarType, aie_dm_resource Resource, typename T2> requires(std::is_same_v<aie_dm_resource_remove_t<T2>, value_type>)
    void store_unaligned_scalar(T2 *ptr) const
    {
        constexpr unsigned num_elems = bits() / type_bits_v<ScalarType>;
        const vector_base<ScalarType, num_elems> tmp = vector_cast_helper<ScalarType, num_elems>(data);

        using aliased_type = add_memory_bank_t<Resource, aie_dm_resource_set_t<ScalarType, aie_dm_resource_get_v<T2>>>;

        aliased_type *ptr2 = (aliased_type *)ptr;

        if constexpr (type_bits_v<ScalarType> > 8) {
            AIE_LOOP_UNROLL_FULL
            for (unsigned i = 0; i < num_elems; ++i)
                ptr2[i] = tmp.get(i);
        }
        else {
            AIE_PREPARE_FOR_PIPELINING
            for (unsigned i = 0; i < num_elems; ++i)
                ptr2[i] = tmp.get(i);
        }
    }

#ifdef AIE_API_EMULATION
    std::array<T, Elems> data;
#else
    vector_storage_t<T, Elems> data;
#endif
};

template <typename T, unsigned... Es>
inline __aie_inline
vector_base<T, (Es + ...)> concat_helper(const vector_base<T, Es>&... vs)
{
    vector_base<T, (Es + ...)> result;
    result.upd_all(vs...);
    return result;
}

} // namespace aie::detail

#endif // __AIE_API_DETAIL_AIE2_VECTOR__HPP__
