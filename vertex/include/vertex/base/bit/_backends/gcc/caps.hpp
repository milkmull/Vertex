#pragma once

#include "vertex/config/macro.hpp"
#include "vertex/config/feature_detection.hpp"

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
