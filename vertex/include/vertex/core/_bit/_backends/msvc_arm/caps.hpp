#pragma once

#include "vertex/core/_bit/_backends/msvc/caps.hpp"

//=============================================================================
// MSVC ARM / ARM64 / ARM64EC bit backend capabilities
//=============================================================================
//
// Builds on the shared msvc layer. Each VX_DETAIL_BIT_MSVC_ARM_HAVE_* macro is
// defined to 1 when the matching intrinsic can be used and left undefined
// otherwise, so a missing capability falls through to the msvc / generic
// layer. Everything used here is part of the baseline architecture on Windows
// ARM, so there are no gates or override macros.

//=========================================================================
// Architecture
//=========================================================================

// ARM64EC is treated as ARM64.
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    #define VX_DETAIL_BIT_MSVC_ARM_ARCH_ARM64 1
#else
    #define VX_DETAIL_BIT_MSVC_ARM_ARCH_ARM32 1
#endif

//=========================================================================
// bit scan: _BitScanForward64 / _BitScanReverse64
//=========================================================================

// ARM64 only. On ARM32 the backend splits into hi/lo halves and uses the
// 32-bit scan.
#if defined(VX_DETAIL_BIT_MSVC_ARM_ARCH_ARM64)
    #define VX_DETAIL_BIT_MSVC_ARM_HAVE_SCAN64 1
#endif

//=========================================================================
// clz: _CountLeadingZeros / _CountLeadingZeros64
//=========================================================================

// Maps to the CLZ instruction (always present on the Windows ARM targets),
// and is zero-safe (returns the width for 0), unlike _BitScanReverse.
// Prefer it over the scans: no branch, no out parameter. For 8/16-bit
// types, widen to 32-bit and subtract the extra width.
#define VX_DETAIL_BIT_MSVC_ARM_HAVE_CLZ 1 // 8/16/32-bit

// On ARM32 the backend splits 64-bit into two 32-bit CLZs.
#if defined(VX_DETAIL_BIT_MSVC_ARM_ARCH_ARM64)
    #define VX_DETAIL_BIT_MSVC_ARM_HAVE_CLZ64 1
#endif

//=========================================================================
// ctz (derived): width - clz(~x & (x - 1))
//=========================================================================

// ~x & (x - 1) is a mask of the trailing zeros, so its leading-zero count
// is width - ctz(x). The identity is zero-safe (zero gives an all-ones mask,
// so the result is the width) and is available whenever CLZ is. It costs a
// couple more instructions than the RBIT + CLZ pair a native trailing-zero
// count would use.
#if defined(VX_DETAIL_BIT_MSVC_ARM_HAVE_CLZ)
    #define VX_DETAIL_BIT_MSVC_ARM_HAVE_CTZ_VIA_CLZ 1
#endif
#if defined(VX_DETAIL_BIT_MSVC_ARM_HAVE_CLZ64)
    #define VX_DETAIL_BIT_MSVC_ARM_HAVE_CTZ64_VIA_CLZ 1
#endif

//=========================================================================
// popcount: _CountOneBits / _CountOneBits64
//=========================================================================

// ARM64 only (NEON CNT + horizontal add). ARM32 has no scalar popcount
// instruction, so it uses the generic SWAR version. For 8/16-bit types,
// zero-extend to 32-bit first.
#if defined(VX_DETAIL_BIT_MSVC_ARM_ARCH_ARM64)

    #define VX_DETAIL_BIT_MSVC_ARM_HAVE_POPCNT   1 // 8/16/32-bit
    #define VX_DETAIL_BIT_MSVC_ARM_HAVE_POPCNT64 1

#endif

//=========================================================================
// constexpr policy (per intrinsic family)
//=========================================================================

// See the msvc layer for what the pair means and how to redefine it. All
// families default to ROUTED.

// clz: _CountLeadingZeros*
#define VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)

// 64-bit scans: _BitScanForward64 / _BitScanReverse64
#define VX_DETAIL_BIT_MSVC_ARM_SCAN64_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_ARM_SCAN64_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)

// popcount: _CountOneBits*
#define VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)
