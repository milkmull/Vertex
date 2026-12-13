#pragma once

#include "vertex/config/macro.hpp"

//=============================================================================
// MSVC bit backend capabilities (x86, x64, ARM32, ARM64, ARM64EC)
//=============================================================================
//
// One file for every MSVC target. Each VX_DETAIL_BIT_MSVC_HAVE_* macro is
// defined to 1 when the intrinsic can be used and left undefined otherwise, so
// a missing capability falls through to the generic version. Availability is
// derived from the target architecture and the compiler version; there are no
// manual override macros and no /arch feature gates.
//
// Constant evaluation is not handled here. The MSVC intrinsics are not
// constexpr, and the public API routes constant-evaluated calls to the generic
// backend, so the backend never needs to think about it.
//
// Scope: the backend only uses intrinsics that exist unconditionally on the
// target (byteswap, rotates, bit scans) plus the ARM64 instructions that are
// part of the baseline ISA (CLZ, CNT). x86 LZCNT/TZCNT/POPCNT are deliberately
// not used: they have no MSVC feature macro, would need /arch:AVX or /arch:AVX2
// as a proxy, and fall back to the bit scans / generic SWAR version otherwise.
//
//   capability        x86          x64          ARM32        ARM64/EC     MSVC
//   ---------------   ----------   ----------   ----------   ----------   ----------
//   BYTESWAP          yes          yes          yes          yes          2003+
//   ROTL/ROTR         yes          yes          yes          yes          2003+ (32/64-bit)
//   ROTL/ROTR_SMALL   yes          yes          yes          yes          2005+ (8/16-bit)
//   SCAN32            yes          yes          yes          yes          2005+
//   SCAN64            -            yes          -            yes          2005+
//   CLZ               -            -            -            yes          2012+
//   CLZ64             -            -            -            yes          2012+
//   POPCOUNT (COB)    -            -            -            yes          2012+
//   POPCOUNT64 (COB)  -            -            -            yes          2012+
//   BUILTIN_BIT_CAST  VS 2019 16.7+ on every target
//
// ARM64 and ARM64EC only exist on MSVC 2012+ or newer, which is already new
// enough for the intrinsics involved, so there is no explicit version test for
// them.
//
// Before MSVC 2005 there is no <intrin.h>; only the CRT-declared byteswap and
// 32/64-bit rotate intrinsics are available there.
//
// CLZ here means the zero-safe form (the instruction returns the width for 0),
// so one instruction serves both the _nz and the total function. Everywhere
// else countl_zero_nz comes from the bit scan and the total form is inherited
// from the generic layer. countr_zero always goes through the bit scan:
// _BitScanForward returns the count directly, and on ARM64 it already lowers
// to RBIT + CLZ.

//=========================================================================
// Architecture
//=========================================================================

// ARM64 is checked first: ARM64EC also defines _M_X64. ARM64EC is treated as
// ARM64. Only the two facts the capabilities below need are derived here: is
// this ARM64, and is this a 64-bit target. A target that matches nothing leaves
// the macros undefined and gets only the architecture-independent capabilities.
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    #define VX_DETAIL_BIT_MSVC_ARCH_ARM64 1
#endif

#if defined(VX_DETAIL_BIT_MSVC_ARCH_ARM64) || defined(_M_X64) || defined(_M_AMD64)
    #define VX_DETAIL_BIT_MSVC_ARCH_64BIT 1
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

// Note the shift parameter types: _rotl8/_rotl16 take `unsigned char`,
// _rotl/_rotl64 take `int`. Mask the shift count in the wrapper.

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
