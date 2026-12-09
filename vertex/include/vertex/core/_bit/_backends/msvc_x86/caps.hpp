#pragma once

#include "vertex/core/_bit/_backends/msvc/caps.hpp"

//=============================================================================
// MSVC x86 / x64 bit backend capabilities
//=============================================================================
//
// Builds on the shared msvc layer (byteswap, rotates, 32-bit scans, constexpr
// helpers). Each VX_DETAIL_BIT_MSVC_X86_HAVE_* macro is defined to 1 when the
// matching intrinsic can be used and left undefined otherwise, so a missing
// capability falls through to the msvc / generic layer.
//
// Availability is derived from the /arch level the translation unit is
// compiled with: /arch:AVX defines __AVX__, /arch:AVX2 (and AVX512) defines
// __AVX2__. The compiler already emits those instructions throughout the
// binary, so gating on them adds no new CPU requirement. There are no manual
// override macros.

//=========================================================================
// Architecture
//=========================================================================

// ARM64EC also defines _M_X64 but is routed to msvc_arm by the selector; the
// guard keeps this file correct if it is ever included directly.
#if defined(_M_X64) && !defined(_M_ARM64EC)
    #define VX_DETAIL_BIT_MSVC_X86_ARCH_X64 1
#else
    #define VX_DETAIL_BIT_MSVC_X86_ARCH_X86 1
#endif

//=========================================================================
// bit scan: _BitScanForward64 / _BitScanReverse64
//=========================================================================

// x64 only. On x86 the backend splits into hi/lo halves and uses the
// 32-bit scan.
#if defined(VX_DETAIL_BIT_MSVC_X86_ARCH_X64)
    #define VX_DETAIL_BIT_MSVC_X86_HAVE_SCAN64 1
#endif

//=========================================================================
// popcount: __popcnt16 / __popcnt / __popcnt64
//=========================================================================

// These emit POPCNT unconditionally, and on CPUs without it that is an
// illegal instruction. MSVC has no POPCNT macro, but every CPU with AVX has
// POPCNT, so /arch:AVX (__AVX__) is the gate. Without it the msvc / generic
// layer is used. There is no 8-bit form: widen to 16-bit.
#if defined(__AVX__)

    #define VX_DETAIL_BIT_MSVC_X86_HAVE_POPCNT 1 // 8/16/32-bit

    // __popcnt64 is x64 only. On x86 the backend adds two 32-bit popcounts.
    #if defined(VX_DETAIL_BIT_MSVC_X86_ARCH_X64)
        #define VX_DETAIL_BIT_MSVC_X86_HAVE_POPCNT64 1
    #endif

#endif

//=========================================================================
// lzcnt: __lzcnt16 / __lzcnt / __lzcnt64
//=========================================================================

// LZCNT (ABM) encodes as REP BSR. On CPUs without it the instruction
// silently executes as BSR and returns a different result (the bit index,
// not the leading zero count) rather than faulting. MSVC has no LZCNT macro,
// but every CPU with AVX2 has it, so /arch:AVX2 (__AVX2__) is the gate.
// There is no 8-bit form: widen to 16-bit and subtract the extra width.
#if defined(__AVX2__)

    #define VX_DETAIL_BIT_MSVC_X86_HAVE_LZCNT 1 // 8/16/32-bit

    #if defined(VX_DETAIL_BIT_MSVC_X86_ARCH_X64)
        #define VX_DETAIL_BIT_MSVC_X86_HAVE_LZCNT64 1
    #endif

#endif

//=========================================================================
// tzcnt: _tzcnt_u32 / _tzcnt_u64
//=========================================================================

// TZCNT (BMI1) encodes as REP BSF, with the same silent-wrong-result
// behaviour on CPUs without it. Gated the same way: AVX2 implies BMI1.
// Narrow types: widen to 32-bit and OR in a sentinel bit so a zero input
// returns the type's width.
#if defined(__AVX2__)

    #define VX_DETAIL_BIT_MSVC_X86_HAVE_TZCNT 1 // 8/16/32-bit

    #if defined(VX_DETAIL_BIT_MSVC_X86_ARCH_X64)
        #define VX_DETAIL_BIT_MSVC_X86_HAVE_TZCNT64 1
    #endif

#endif

//=========================================================================
// constexpr policy (per intrinsic family)
//=========================================================================

// See the msvc layer for what the pair means and how to redefine it. All
// families default to ROUTED.

// popcount: __popcnt*
#define VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_X86_POPCNT_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)

// lzcnt: __lzcnt*
#define VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_X86_LZCNT_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)

// tzcnt: _tzcnt_*
#define VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_X86_TZCNT_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)

// 64-bit scans: _BitScanForward64 / _BitScanReverse64
#define VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEXPR      VX_DETAIL_BIT_MSVC_ROUTED_CONSTEXPR
#define VX_DETAIL_BIT_MSVC_X86_SCAN64_CONSTEVAL(...) VX_DETAIL_BIT_MSVC_ROUTED_CONSTEVAL(__VA_ARGS__)
