#pragma once

#include "vertex/config/macro.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/_bit/_backends/gcc/caps.hpp"

// Every macro here is defined only when the matching VX_DETAIL_BIT_GCC_HAVE_*
// capability is set, so a missing macro means "fall through to the generic
// version". The builtins are compiler-provided, so there are no headers to
// include and no #pragma intrinsic. Narrow (8/16-bit) inputs are cast to their
// unsigned type first, so a signed argument is zero-extended, never
// sign-extended, before widening.
//
// The builtins are portable across targets and widths (the compiler lowers the
// 64-bit forms itself on 32-bit targets), so unlike the MSVC backend nothing
// here needs a hi/lo split.

//=========================================================================
// byteswap: __builtin_bswap16 / __builtin_bswap32 / __builtin_bswap64
//=========================================================================

// byteswap_8 is the identity and stays generic.
#if defined(VX_DETAIL_BIT_GCC_HAVE_BYTESWAP16)

    #define VX_DETAIL_BIT_GCC_BYTESWAP_16(x) static_cast<uint16_t>(__builtin_bswap16(static_cast<uint16_t>(x)))

#endif

#if defined(VX_DETAIL_BIT_GCC_HAVE_BYTESWAP)

    #define VX_DETAIL_BIT_GCC_BYTESWAP_32(x) static_cast<uint32_t>(__builtin_bswap32(static_cast<uint32_t>(x)))
    #define VX_DETAIL_BIT_GCC_BYTESWAP_64(x) static_cast<uint64_t>(__builtin_bswap64(static_cast<uint64_t>(x)))

#endif

//=========================================================================
// rotates (Clang: the count is taken modulo the bit width, so these are total)
//=========================================================================

// The count is cast to the builtin's own unsigned type. Truncating it first
// does not change the result, because every width divides the truncated
// type's range (256, 65536, ...). rotr is provided too: generic rotr is
// rotl(0 - r), an extra negate.
#if defined(VX_DETAIL_BIT_GCC_HAVE_ROTL)

    #define VX_DETAIL_BIT_GCC_ROTL_8(x, r) \
        static_cast<uint8_t>(__builtin_rotateleft8(static_cast<uint8_t>(x), static_cast<uint8_t>(r)))
    #define VX_DETAIL_BIT_GCC_ROTL_16(x, r) \
        static_cast<uint16_t>(__builtin_rotateleft16(static_cast<uint16_t>(x), static_cast<uint16_t>(r)))
    #define VX_DETAIL_BIT_GCC_ROTL_32(x, r) \
        static_cast<uint32_t>(__builtin_rotateleft32(static_cast<uint32_t>(x), static_cast<uint32_t>(r)))
    #define VX_DETAIL_BIT_GCC_ROTL_64(x, r) \
        static_cast<uint64_t>(__builtin_rotateleft64(static_cast<uint64_t>(x), static_cast<uint64_t>(r)))

#endif

#if defined(VX_DETAIL_BIT_GCC_HAVE_ROTR)

    #define VX_DETAIL_BIT_GCC_ROTR_8(x, r) \
        static_cast<uint8_t>(__builtin_rotateright8(static_cast<uint8_t>(x), static_cast<uint8_t>(r)))
    #define VX_DETAIL_BIT_GCC_ROTR_16(x, r) \
        static_cast<uint16_t>(__builtin_rotateright16(static_cast<uint16_t>(x), static_cast<uint16_t>(r)))
    #define VX_DETAIL_BIT_GCC_ROTR_32(x, r) \
        static_cast<uint32_t>(__builtin_rotateright32(static_cast<uint32_t>(x), static_cast<uint32_t>(r)))
    #define VX_DETAIL_BIT_GCC_ROTR_64(x, r) \
        static_cast<uint64_t>(__builtin_rotateright64(static_cast<uint64_t>(x), static_cast<uint64_t>(r)))

#endif

//=========================================================================
// popcount (hardware-gated on GCC, see caps.hpp)
//=========================================================================

#if defined(VX_DETAIL_BIT_GCC_HAVE_POPCOUNT)

    // No 8/16-bit forms: the zero-extended value is counted.
    #define VX_DETAIL_BIT_GCC_POPCOUNT_8(x)  static_cast<int>(__builtin_popcount(static_cast<unsigned int>(static_cast<uint8_t>(x))))
    #define VX_DETAIL_BIT_GCC_POPCOUNT_16(x) static_cast<int>(__builtin_popcount(static_cast<unsigned int>(static_cast<uint16_t>(x))))
    #define VX_DETAIL_BIT_GCC_POPCOUNT_32(x) static_cast<int>(__builtin_popcount(static_cast<unsigned int>(x)))
    #define VX_DETAIL_BIT_GCC_POPCOUNT_64(x) static_cast<int>(__builtin_popcountll(static_cast<unsigned long long>(x)))

#endif

//=========================================================================
// log2_floor_nz (x != 0): (width - 1) - clz
//=========================================================================

#if defined(VX_DETAIL_BIT_GCC_HAVE_CLZ)

    // 8/16-bit inputs are zero-extended, which leaves the index unchanged.
    #define VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_8(x)  (31 - static_cast<int>(__builtin_clz(static_cast<unsigned int>(static_cast<uint8_t>(x)))))
    #define VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_16(x) (31 - static_cast<int>(__builtin_clz(static_cast<unsigned int>(static_cast<uint16_t>(x)))))
    #define VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_32(x) (31 - static_cast<int>(__builtin_clz(static_cast<unsigned int>(x))))
    #define VX_DETAIL_BIT_GCC_LOG2_FLOOR_NZ_64(x) (63 - static_cast<int>(__builtin_clzll(static_cast<unsigned long long>(x))))

#endif

//=========================================================================
// countl_zero_nz (x != 0) / countl_zero
//=========================================================================

// __builtin_clz is undefined for 0, so it serves the _nz forms: narrow types
// are widened to 32-bit and the extra width is subtracted. The total forms use
// __builtin_clzg with the type's width as the fallback (one instruction where
// a zero-safe clz exists), and are absent without it, so the generic
// `x == 0 ? width : nz` is inherited. The clzg argument is cast to the exact
// unsigned type so it is not promoted: the count is relative to that width.
#if defined(VX_DETAIL_BIT_GCC_HAVE_CLZ)

    #define VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_8(x)  (static_cast<int>(__builtin_clz(static_cast<unsigned int>(static_cast<uint8_t>(x)))) - 24)
    #define VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_16(x) (static_cast<int>(__builtin_clz(static_cast<unsigned int>(static_cast<uint16_t>(x)))) - 16)
    #define VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_32(x) static_cast<int>(__builtin_clz(static_cast<unsigned int>(x)))
    #define VX_DETAIL_BIT_GCC_COUNTL_ZERO_NZ_64(x) static_cast<int>(__builtin_clzll(static_cast<unsigned long long>(x)))

#endif

#if defined(VX_DETAIL_BIT_GCC_HAVE_CLZG)

    #define VX_DETAIL_BIT_GCC_COUNTL_ZERO_8(x)  static_cast<int>(__builtin_clzg(static_cast<uint8_t>(x), 8))
    #define VX_DETAIL_BIT_GCC_COUNTL_ZERO_16(x) static_cast<int>(__builtin_clzg(static_cast<uint16_t>(x), 16))
    #define VX_DETAIL_BIT_GCC_COUNTL_ZERO_32(x) static_cast<int>(__builtin_clzg(static_cast<uint32_t>(x), 32))
    #define VX_DETAIL_BIT_GCC_COUNTL_ZERO_64(x) static_cast<int>(__builtin_clzg(static_cast<uint64_t>(x), 64))

#endif

//=========================================================================
// countr_zero_nz (x != 0) / countr_zero
//=========================================================================

// Same split as clz: __builtin_ctz (undefined for 0) for the _nz forms, where
// the zero-extension leaves the count unchanged, and __builtin_ctzg with the
// type's width as the fallback for the total forms.
#if defined(VX_DETAIL_BIT_GCC_HAVE_CTZ)

    #define VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_8(x)  static_cast<int>(__builtin_ctz(static_cast<unsigned int>(static_cast<uint8_t>(x))))
    #define VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_16(x) static_cast<int>(__builtin_ctz(static_cast<unsigned int>(static_cast<uint16_t>(x))))
    #define VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_32(x) static_cast<int>(__builtin_ctz(static_cast<unsigned int>(x)))
    #define VX_DETAIL_BIT_GCC_COUNTR_ZERO_NZ_64(x) static_cast<int>(__builtin_ctzll(static_cast<unsigned long long>(x)))

#endif

#if defined(VX_DETAIL_BIT_GCC_HAVE_CTZG)

    #define VX_DETAIL_BIT_GCC_COUNTR_ZERO_8(x)  static_cast<int>(__builtin_ctzg(static_cast<uint8_t>(x), 8))
    #define VX_DETAIL_BIT_GCC_COUNTR_ZERO_16(x) static_cast<int>(__builtin_ctzg(static_cast<uint16_t>(x), 16))
    #define VX_DETAIL_BIT_GCC_COUNTR_ZERO_32(x) static_cast<int>(__builtin_ctzg(static_cast<uint32_t>(x), 32))
    #define VX_DETAIL_BIT_GCC_COUNTR_ZERO_64(x) static_cast<int>(__builtin_ctzg(static_cast<uint64_t>(x), 64))

#endif

//=========================================================================
// bit_cast
//=========================================================================

// __builtin_bit_cast: GCC 11, Clang 9. It is constexpr, so it needs no
// constant-evaluation routing.
#if defined(VX_DETAIL_BIT_GCC_HAVE_BUILTIN_BIT_CAST)
    #define VX_DETAIL_BIT_GCC_BIT_CAST(T, src) __builtin_bit_cast(T, src)
#endif
