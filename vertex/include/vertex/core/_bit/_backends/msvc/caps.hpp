#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/config/feature_detection.hpp"
#include "vertex/config/macro.hpp"

//=============================================================================
// MSVC bit backend capabilities (shared layer)
//=============================================================================
//
// Only real MSVC reaches this layer (clang and clang-cl are routed to the gcc
// backend by the selector). Everything here is available on every MSVC target
// (x86, x64, ARM, ARM64, ARM64EC) and is shared with the arch layers, which
// include this file.

//=========================================================================
// constexpr policy (per intrinsic family)
//=========================================================================

// Intrinsics are not constexpr. An override can still be constexpr by
// routing constant evaluation to the layer below, which needs
// is_constant_evaluated. Without it the override is a plain inline function
// and constexpr callers lose out.
#if VX_HAVE_IS_CONSTANT_EVALUATED
    #define VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR constexpr
    #define VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(...) \
        if (VX_IS_CONSTANT_EVALUATED()) \
        { \
            __VA_ARGS__ \
        }
#else
    #define VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR inline
    #define VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(...)
#endif

// Each intrinsic family below has its own pair of macros, because
// constexpr-ness is a property of the individual intrinsic:
//
//   VX_DETAIL_BIT_MSVC_<FAMILY>_CONSTEXPR       specifier of every override in the family
//   VX_DETAIL_BIT_MSVC_<FAMILY>_CONSTEVAL(...)  statement placed first in each override
//
// All families default to ROUTED (the intrinsic is not constexpr, so constant
// evaluation is sent to the layer below). For an intrinsic that is verified
// usable in constant expressions, redefine its pair to skip the routing:
//
//   #define VX_DETAIL_BIT_MSVC_<FAMILY>_CONSTEXPR constexpr
//   #define VX_DETAIL_BIT_MSVC_<FAMILY>_CONSTEVAL(...)
//
// For one that can never be constexpr and has no routing available, use
// `inline` for the first macro and an empty second macro.
//
// bit_cast is separate: __builtin_bit_cast is constexpr, so it needs neither.

// byteswap: _byteswap_*
#define VX_DETAIL_BIT_MSVC_BYTESWAP_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_BYTESWAP_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)

// rotates: _rotl* / _rotr*
#define VX_DETAIL_BIT_MSVC_ROTATE_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_ROTATE_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)

// 32-bit scans (and the widened / split forms built on them): _BitScan*
#define VX_DETAIL_BIT_MSVC_SCAN32_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_SCAN32_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)

//=========================================================================
// byteswap: _byteswap_ushort / _byteswap_ulong / _byteswap_uint64
//=========================================================================

// _byteswap_ulong takes `unsigned long`, which is 32-bit on all Windows
// targets.
#define VX_DETAIL_BIT_MSVC_HAVE_BYTESWAP 1

//=========================================================================
// rotates: _rotl8/_rotl16/_rotl/_rotl64 and the _rotr equivalents
//=========================================================================

// Note the shift parameter types: _rotl8/_rotl16 take `unsigned char`,
// _rotl/_rotl64 take `int`. Mask the shift count in the wrapper.
#define VX_DETAIL_BIT_MSVC_HAVE_ROTATE 1

//=========================================================================
// bit scan: _BitScanForward / _BitScanReverse
//=========================================================================

// 32-bit scans exist on all targets. The 64-bit scans exist on 64-bit
// targets only, so they are declared in the arch layers (msvc_x86 /
// msvc_arm), which split into hi/lo halves where needed.
#define VX_DETAIL_BIT_MSVC_HAVE_SCAN32 1

//=========================================================================
// bit_cast
//=========================================================================

// __builtin_bit_cast: VS 2019 16.7 (_MSC_VER 1927). It is constexpr, so it
// needs no IF_CONSTEVAL routing.
#if _MSC_VER >= 1927
    #define VX_DETAIL_BIT_MSVC_HAVE_BUILTIN_BIT_CAST 1
#endif
