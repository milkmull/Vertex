#pragma once

#include "vertex/config/macro.hpp"

//=========================================================================
// Architecture
//=========================================================================

// ARM is checked first: ARM64EC also defines _M_X64. ARM64EC is treated as
// ARM64. A target that matches nothing here leaves every ARCH_* macro
// undefined and gets only the architecture-independent capabilities below.
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    #define VX_DETAIL_BIT_MSVC_ARCH_ARM64 1
#elif defined(_M_ARM)
    #define VX_DETAIL_BIT_MSVC_ARCH_ARM32 1
#elif defined(_M_X64) || defined(_M_AMD64)
    #define VX_DETAIL_BIT_MSVC_ARCH_X64 1
#elif defined(_M_IX86)
    #define VX_DETAIL_BIT_MSVC_ARCH_X86 1
#endif

#if defined(VX_DETAIL_BIT_MSVC_ARCH_X64) || defined(VX_DETAIL_BIT_MSVC_ARCH_ARM64)
    #define VX_DETAIL_BIT_MSVC_ARCH_64BIT 1
#endif

//=========================================================================
// x86 / x64 popcount: __popcnt / __popcnt64
//=========================================================================

// POPCNT is not part of the baseline x86 or x64 instruction sets, so the
// backend checks for it at run time (unless /arch:AVX or higher guarantees
// it). clang-cl needs a target feature for these, so it is left out.
#if defined(_MSC_VER) && _MSC_VER >= 1910 && !defined(__clang__) && (defined(VX_DETAIL_BIT_MSVC_ARCH_X64) || defined(VX_DETAIL_BIT_MSVC_ARCH_X86))
    #define VX_DETAIL_BIT_MSVC_HAVE_POPCNT 1
#endif

//=========================================================================
// byteswap: _byteswap_ushort / _byteswap_ulong / _byteswap_uint64
//=========================================================================

// Declared by the CRT in <stdlib.h>, so available before <intrin.h> existed.
// _byteswap_ulong takes `unsigned long`, which is 32-bit on all Windows
// targets.
#if defined(_MSC_VER) && _MSC_VER >= 1310
    #define VX_DETAIL_BIT_MSVC_HAVE_BYTESWAP 1
#endif

//=========================================================================
// rotates: _rotl8/_rotl16/_rotl/_rotl64 and the _rotr equivalents
//=========================================================================

// 32/64-bit forms: declared by the CRT in <stdlib.h>.
#if defined(_MSC_VER) && _MSC_VER >= 1310
    #define VX_DETAIL_BIT_MSVC_HAVE_ROTL 1
    #define VX_DETAIL_BIT_MSVC_HAVE_ROTR 1
#endif

// 8/16-bit forms: these arrived with <intrin.h> (MSVC 2005).
#if defined(_MSC_VER) && _MSC_VER >= 1400
    #define VX_DETAIL_BIT_MSVC_HAVE_ROTL_SMALL 1
    #define VX_DETAIL_BIT_MSVC_HAVE_ROTR_SMALL 1
#endif

//=========================================================================
// bit scan: _BitScanForward / _BitScanReverse
//=========================================================================

// Both come from <intrin.h>, so they need MSVC 2005. Below that the scan
// based functions all fall through to the generic version.

// 32-bit scans exist on all targets. _BitScanReverse returns the index of the
// highest set bit (log2_floor directly), and _BitScanForward the index of the
// lowest (countr_zero_nz directly). Both leave the index undefined for 0.
// 8/16-bit values are zero-extended, which is exact for a non-zero input.
#if defined(_MSC_VER) && _MSC_VER >= 1400
    #define VX_DETAIL_BIT_MSVC_HAVE_SCAN32 1
#endif

// The 64-bit scans exist on 64-bit targets only. Elsewhere the backend splits
// into hi/lo halves and uses the 32-bit scan.
#if defined(_MSC_VER) && _MSC_VER >= 1400 && defined(VX_DETAIL_BIT_MSVC_ARCH_64BIT)
    #define VX_DETAIL_BIT_MSVC_HAVE_SCAN64 1
#endif

//=========================================================================
// ARM64 baseline instructions: clz, popcount
//=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_ARCH_ARM64)

    // _CountLeadingZeros / _CountLeadingZeros64 map to the CLZ instruction,
    // always present on ARM64. They are zero-safe and have no out parameter, so
    // they are preferred over _BitScanReverse. For 8/16-bit types, widen to
    // 32-bit and subtract the extra width.
    #define VX_DETAIL_BIT_MSVC_HAVE_CLZ   1 // 8/16/32-bit
    #define VX_DETAIL_BIT_MSVC_HAVE_CLZ64 1

    // _CountOneBits / _CountOneBits64 (NEON CNT + horizontal add). For 8/16-bit
    // types, zero-extend to 32-bit first. x86 and ARM32 keep the generic SWAR
    // version: ARM32 has no scalar popcount, and x86 POPCNT is not used (see
    // the scope note at the top).
    #define VX_DETAIL_BIT_MSVC_HAVE_COB   1 // 8/16/32-bit
    #define VX_DETAIL_BIT_MSVC_HAVE_COB64 1

#endif

//=========================================================================
// bit_cast
//=========================================================================

// __builtin_bit_cast: VS 2019 16.7 (_MSC_VER 1927). It is constexpr, so it
// needs no constant-evaluation routing.
#if defined(_MSC_VER) && _MSC_VER >= 1927
    #define VX_DETAIL_BIT_MSVC_HAVE_BUILTIN_BIT_CAST 1
#endif

// Used by the front end to declare bit_cast. The generic fallback copies
// through memory and cannot be constexpr, so without the builtin the
// declaration is not constexpr either. Always defined (to `constexpr` or to
// nothing), so the front end can use it unconditionally.
#if defined(VX_DETAIL_BIT_MSVC_HAVE_BUILTIN_BIT_CAST)
    #define VX_DETAIL_BIT_CAST_CONSTEXPR constexpr
#else
    #define VX_DETAIL_BIT_CAST_CONSTEXPR
#endif
