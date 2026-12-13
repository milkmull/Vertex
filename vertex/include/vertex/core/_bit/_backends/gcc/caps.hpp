#pragma once

#include "vertex/config/macro.hpp"
#include "vertex/config/feature_detection.hpp"

//=============================================================================
// GCC / Clang bit backend capabilities
//=============================================================================
//
// One layer for every GCC-compatible target. Each VX_DETAIL_BIT_GCC_HAVE_*
// macro is defined to 1 when the builtin can be used and left undefined
// otherwise, so a missing capability falls through to the generic version.
// Availability is derived from __has_builtin where the compiler has it, and
// from the compiler version otherwise; there are no manual override macros.
//
// Constant evaluation is not handled here. The public API routes
// constant-evaluated calls to the generic backend, so the backend never needs
// to think about it.
//
// Unlike MSVC, the GCC builtins are portable across targets and widths: the
// compiler lowers __builtin_clzll, __builtin_popcountll, ... itself on 32-bit
// targets, so there is no hi/lo splitting in this backend and no per-arch
// capability.
//
//   capability        GCC          Clang
//   ---------------   ----------   ----------------------------------
//   BYTESWAP16        4.8+         __has_builtin
//   BYTESWAP (32/64)  4.3+         __has_builtin
//   ROTL/ROTR         -            7+ (__builtin_rotateleft/right{8..64})
//   CLZ, CTZ          3.4+         3.4+ (nz forms, undefined for 0)
//   CLZG, CTZG        14+          19+  (total forms, type-generic)
//   POPCOUNT          hardware     always
//   BUILTIN_BIT_CAST  11+          9+
//
// Notes on individual capabilities:
//
//   ROTL/ROTR: GCC has no rotate builtins, but it (like Clang) recognizes the
//   (x << r) | (x >> (-r & (w - 1))) idiom, so GCC inherits the generic
//   version. The Clang builtins are used because they emit a rotate even at
//   -O0 and take the count modulo the width.
//
//   CLZ/CTZ: __builtin_clz/ctz are undefined for 0, so they serve the _nz
//   forms (and log2_floor_nz). The total forms use __builtin_clzg/ctzg with a
//   fallback value where available: one instruction on targets with a
//   zero-safe clz/ctz (ARM64, x86 with LZCNT/TZCNT), and the same
//   bsr/bsf-plus-select as the generic version elsewhere, so it is never worse.
//   Without the g-builtins the total forms stay generic (x == 0 ? width : nz).
//
//   POPCOUNT: Clang always expands __builtin_popcount inline. GCC without a
//   hardware popcount emits a call into libgcc (a table lookup), which is
//   slower than the generic SWAR version, so on GCC the builtin is only used
//   where the target is known to have the instruction: x86 with POPCNT
//   (-mpopcnt or -march), AArch64 (NEON CNT), and RISC-V with Zbb. Anywhere
//   else GCC inherits the generic SWAR version.

//=========================================================================
// Detection helpers
//=========================================================================


// Clang reports itself as GCC 4.2, so a version test only means something for
// the capabilities that are older than that or that clang is known to share.
// Anything newer is tested with __has_builtin.
#if defined(__GNUC__) && defined(__GNUC_MINOR__)
    #define VX_DETAIL_BIT_GCC_AT_LEAST(maj, min) ((__GNUC__ > (maj)) || (__GNUC__ == (maj) && __GNUC_MINOR__ >= (min)))
#else
    #define VX_DETAIL_BIT_GCC_AT_LEAST(maj, min) 0
#endif

//=========================================================================
// byteswap: __builtin_bswap16 / __builtin_bswap32 / __builtin_bswap64
//=========================================================================

// byteswap_8 is the identity and stays generic.
#if VX_HAS_BUILTIN(__builtin_bswap16) || VX_DETAIL_BIT_GCC_AT_LEAST(4, 8)
    #define VX_DETAIL_BIT_GCC_HAVE_BYTESWAP16 1
#endif

#if VX_HAS_BUILTIN(__builtin_bswap32) || VX_DETAIL_BIT_GCC_AT_LEAST(4, 3)
    #define VX_DETAIL_BIT_GCC_HAVE_BYTESWAP 1 // 32/64-bit
#endif

//=========================================================================
// rotates: __builtin_rotateleft{8,16,32,64} and the rotateright equivalents
//=========================================================================

// Clang only (see the notes above). The rotate amount is taken modulo the bit
// width, so the functions are total without masking.
#if VX_HAS_BUILTIN(__builtin_rotateleft32)
    #define VX_DETAIL_BIT_GCC_HAVE_ROTL 1
#endif

#if VX_HAS_BUILTIN(__builtin_rotateright32)
    #define VX_DETAIL_BIT_GCC_HAVE_ROTR 1
#endif

//=========================================================================
// clz / ctz: __builtin_clz{,ll} / __builtin_ctz{,ll}
//=========================================================================

// Undefined for 0: these serve the _nz forms and log2_floor_nz. 8/16-bit
// types are zero-extended to unsigned int first, which is exact for a
// non-zero input.
#if VX_DETAIL_BIT_GCC_AT_LEAST(3, 4)
    #define VX_DETAIL_BIT_GCC_HAVE_CLZ 1
    #define VX_DETAIL_BIT_GCC_HAVE_CTZ 1
#endif

// Type-generic total forms: __builtin_clzg(x, fallback) / __builtin_ctzg(x,
// fallback) return the fallback for 0, and work on any unsigned width.
#if VX_HAS_BUILTIN(__builtin_clzg)
    #define VX_DETAIL_BIT_GCC_HAVE_CLZG 1
#endif

#if VX_HAS_BUILTIN(__builtin_ctzg)
    #define VX_DETAIL_BIT_GCC_HAVE_CTZG 1
#endif

//=========================================================================
// popcount: __builtin_popcount / __builtin_popcountll
//=========================================================================

#if defined(__clang__)

    #define VX_DETAIL_BIT_GCC_HAVE_POPCOUNT 1

#elif VX_DETAIL_BIT_GCC_AT_LEAST(3, 4) && (defined(__POPCNT__) || defined(__aarch64__) || defined(__riscv_zbb))

    #define VX_DETAIL_BIT_GCC_HAVE_POPCOUNT 1

#endif

//=========================================================================
// bit_cast
//=========================================================================

// __builtin_bit_cast: GCC 11, Clang 9. It is constexpr, so it needs no
// constant-evaluation routing.
#if VX_HAS_BUILTIN(__builtin_bit_cast)
    #define VX_DETAIL_BIT_GCC_HAVE_BUILTIN_BIT_CAST 1
#elif !defined(__clang__) && VX_DETAIL_BIT_GCC_AT_LEAST(11, 0)
    #define VX_DETAIL_BIT_GCC_HAVE_BUILTIN_BIT_CAST 1
#endif

// Used by the front end to declare bit_cast. The generic fallback copies
// through memory and cannot be constexpr, so without the builtin the
// declaration is not constexpr either. Always defined (to `constexpr` or to
// nothing), so the front end can use it unconditionally.
#if defined(VX_DETAIL_BIT_GCC_HAVE_BUILTIN_BIT_CAST)
    #define VX_DETAIL_BIT_CAST_CONSTEXPR constexpr
#else
    #define VX_DETAIL_BIT_CAST_CONSTEXPR
#endif
