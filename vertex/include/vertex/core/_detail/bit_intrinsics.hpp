#pragma once

#include "vertex/config/compiler.hpp"
#include "vertex/config/cxx_features.hpp"
#include "vertex/config/language.hpp"
#include "vertex/config/macro.hpp"

#if defined(_MSC_VER)
    #include <intrin.h>
#endif

// Runtime only (non constexpr) intrinsics: MSVC and compilers mimicking it.
// They are only usable if constant evaluation can be detected.
#if defined(_MSC_VER) && VX_HAVE_IS_CONSTANT_EVALUATED
    #define VX_DETAIL_BIT_MSVC_RUNTIME
#endif

//=========================================================================
// byteswap
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_bswap16)
    #define VX_DETAIL_BIT_BYTESWAP16(x) __builtin_bswap16((unsigned short)(x))
    #define VX_DETAIL_BIT_BYTESWAP16_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_BYTESWAP16(x) _byteswap_ushort((unsigned short)(x))
#endif

#if VX_HAS_BUILTIN(__builtin_bswap32)
    #define VX_DETAIL_BIT_BYTESWAP32(x) __builtin_bswap32((unsigned int)(x))
    #define VX_DETAIL_BIT_BYTESWAP32_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_BYTESWAP32(x) ((unsigned int)_byteswap_ulong((unsigned long)(x)))
#endif

#if VX_HAS_BUILTIN(__builtin_bswap64)
    #define VX_DETAIL_BIT_BYTESWAP64(x) __builtin_bswap64((unsigned long long)(x))
    #define VX_DETAIL_BIT_BYTESWAP64_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_BYTESWAP64(x) _byteswap_uint64((unsigned __int64)(x))
#endif

//=========================================================================
// rotl
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_rotateleft8)
    #define VX_DETAIL_BIT_ROTL8(x, r) __builtin_rotateleft8((unsigned char)(x), (unsigned char)(r))
    #define VX_DETAIL_BIT_ROTL8_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_ROTL8(x, r) _rotl8((unsigned char)(x), (unsigned char)(r))
#endif

#if VX_HAS_BUILTIN(__builtin_rotateleft16)
    #define VX_DETAIL_BIT_ROTL16(x, r) __builtin_rotateleft16((unsigned short)(x), (unsigned short)(r))
    #define VX_DETAIL_BIT_ROTL16_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_ROTL16(x, r) _rotl16((unsigned short)(x), (unsigned char)(r))
#endif

#if VX_HAS_BUILTIN(__builtin_rotateleft32)
    #define VX_DETAIL_BIT_ROTL32(x, r) __builtin_rotateleft32((unsigned int)(x), (unsigned int)(r))
    #define VX_DETAIL_BIT_ROTL32_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_ROTL32(x, r) ((unsigned int)_rotl((unsigned int)(x), (int)(r)))
#endif

#if VX_HAS_BUILTIN(__builtin_rotateleft64)
    #define VX_DETAIL_BIT_ROTL64(x, r) __builtin_rotateleft64((unsigned long long)(x), (unsigned long long)(r))
    #define VX_DETAIL_BIT_ROTL64_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_ROTL64(x, r) _rotl64((unsigned __int64)(x), (int)(r))
#endif

//=========================================================================
// rotr
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_rotateright8)
    #define VX_DETAIL_BIT_ROTR8(x, r) __builtin_rotateright8((unsigned char)(x), (unsigned char)(r))
    #define VX_DETAIL_BIT_ROTR8_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_ROTR8(x, r) _rotr8((unsigned char)(x), (unsigned char)(r))
#endif

#if VX_HAS_BUILTIN(__builtin_rotateright16)
    #define VX_DETAIL_BIT_ROTR16(x, r) __builtin_rotateright16((unsigned short)(x), (unsigned short)(r))
    #define VX_DETAIL_BIT_ROTR16_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_ROTR16(x, r) _rotr16((unsigned short)(x), (unsigned char)(r))
#endif

#if VX_HAS_BUILTIN(__builtin_rotateright32)
    #define VX_DETAIL_BIT_ROTR32(x, r) __builtin_rotateright32((unsigned int)(x), (unsigned int)(r))
    #define VX_DETAIL_BIT_ROTR32_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_ROTR32(x, r) ((unsigned int)_rotr((unsigned int)(x), (int)(r)))
#endif

#if VX_HAS_BUILTIN(__builtin_rotateright64)
    #define VX_DETAIL_BIT_ROTR64(x, r) __builtin_rotateright64((unsigned long long)(x), (unsigned long long)(r))
    #define VX_DETAIL_BIT_ROTR64_CONSTEXPR
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME)
    #define VX_DETAIL_BIT_ROTR64(x, r) _rotr64((unsigned __int64)(x), (int)(r))
#endif

//=========================================================================
// countl_zero / countr_zero
//=========================================================================

// The builtins are undefined for x == 0: the caller is responsible for the zero test.

#if VX_HAS_BUILTIN(__builtin_clz)
    #define VX_DETAIL_BIT_CLZ32(x) __builtin_clz((unsigned int)(x))
    #define VX_DETAIL_BIT_CLZ32_CONSTEXPR
#endif

#if VX_HAS_BUILTIN(__builtin_clzll)
    #define VX_DETAIL_BIT_CLZ64(x) __builtin_clzll((unsigned long long)(x))
    #define VX_DETAIL_BIT_CLZ64_CONSTEXPR
#endif

#if VX_HAS_BUILTIN(__builtin_ctz)
    #define VX_DETAIL_BIT_CTZ32(x) __builtin_ctz((unsigned int)(x))
    #define VX_DETAIL_BIT_CTZ32_CONSTEXPR
#endif

#if VX_HAS_BUILTIN(__builtin_ctzll)
    #define VX_DETAIL_BIT_CTZ64(x) __builtin_ctzll((unsigned long long)(x))
    #define VX_DETAIL_BIT_CTZ64_CONSTEXPR
#endif

// MSVC bit scans. These return non zero if mask != 0 and store the bit index
// in *index_ptr (an lvalue address of unsigned long). They are runtime only.
#if defined(VX_DETAIL_BIT_MSVC_RUNTIME)

    #define VX_DETAIL_BIT_BITSCAN_REVERSE32(index_ptr, mask) _BitScanReverse((unsigned long*)(index_ptr), (unsigned long)(mask))
    #define VX_DETAIL_BIT_BITSCAN_FORWARD32(index_ptr, mask) _BitScanForward((unsigned long*)(index_ptr), (unsigned long)(mask))

    // The 64 bit scans do not exist on 32 bit targets.
    #if defined(_M_X64) || defined(_M_ARM64) || defined(_M_ARM64EC)
        #define VX_DETAIL_BIT_BITSCAN_REVERSE64(index_ptr, mask) _BitScanReverse64((unsigned long*)(index_ptr), (unsigned __int64)(mask))
        #define VX_DETAIL_BIT_BITSCAN_FORWARD64(index_ptr, mask) _BitScanForward64((unsigned long*)(index_ptr), (unsigned __int64)(mask))
    #endif

#endif

//=========================================================================
// popcount
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_popcount)
    #define VX_DETAIL_BIT_POPCOUNT32(x) __builtin_popcount((unsigned int)(x))
    #define VX_DETAIL_BIT_POPCOUNT32_CONSTEXPR
// __popcnt needs hardware POPCNT and only exists on x86/x64 MSVC.
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME) && (defined(_M_X64) || defined(_M_IX86))
    #define VX_DETAIL_BIT_POPCOUNT32(x) ((int)__popcnt((unsigned int)(x)))
#endif

#if VX_HAS_BUILTIN(__builtin_popcountll)
    #define VX_DETAIL_BIT_POPCOUNT64(x) __builtin_popcountll((unsigned long long)(x))
    #define VX_DETAIL_BIT_POPCOUNT64_CONSTEXPR
// __popcnt64 does not exist on 32 bit x86. There the caller combines two POPCOUNT32.
#elif defined(VX_DETAIL_BIT_MSVC_RUNTIME) && defined(_M_X64)
    #define VX_DETAIL_BIT_POPCOUNT64(x) ((int)__popcnt64((unsigned __int64)(x)))
#endif

//=========================================================================
// bit_cast
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_bit_cast)
    #define VX_DETAIL_BIT_CAST(To, src) __builtin_bit_cast(To, src)
    #define VX_DETAIL_BIT_CAST_CONSTEXPR
#endif

#undef VX_DETAIL_BIT_MSVC_RUNTIME
