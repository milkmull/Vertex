#pragma once

#include "vertex/core/_bit/_backends/gcc/caps.hpp"
#include "vertex/core/_bit/_backends/generic/bit_ops.hpp"

#if defined(VX_DETAIL_BIT_GCC_AVAILABLE)

namespace vx {
namespace bit {
namespace detail {

template <typename Derived>
struct bit_ops_gcc : bit_ops_generic<Derived>
{
    // Every override below is constexpr: the builtins are constant-evaluable,
    // so no constant-evaluation routing is needed.

    //=============================================================================
    // bit_cast
    //=============================================================================

    #if defined(VX_DETAIL_BIT_GCC_HAVE_BUILTIN_BIT_CAST)

    template <typename To, typename From>
    static constexpr To bit_cast(const From& src) noexcept
    {
        return __builtin_bit_cast(To, src);
    }

    #endif

    //=============================================================================
    // byteswap (byteswap_8 is the identity)
    //=============================================================================

    #if defined(VX_DETAIL_BIT_GCC_HAVE_BYTESWAP)

    static constexpr uint16_t byteswap_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(__builtin_bswap16(x));
    }

    static constexpr uint32_t byteswap_32(uint32_t x) noexcept
    {
        return static_cast<uint32_t>(__builtin_bswap32(x));
    }

    static constexpr uint64_t byteswap_64(uint64_t x) noexcept
    {
        return static_cast<uint64_t>(__builtin_bswap64(x));
    }

    #endif

    //=============================================================================
    // popcount
    //=============================================================================

    #if defined(VX_DETAIL_BIT_GCC_HAVE_POPCOUNT)

    static constexpr int popcount_8(uint8_t x) noexcept
    {
        return __builtin_popcount(x);
    }

    static constexpr int popcount_16(uint16_t x) noexcept
    {
        return __builtin_popcount(x);
    }

    static constexpr int popcount_32(uint32_t x) noexcept
    {
        return __builtin_popcount(x);
    }

    static constexpr int popcount_64(uint64_t x) noexcept
    {
        return __builtin_popcountll(x);
    }

    #endif

    //=============================================================================
    // countl_zero_nz / countr_zero_nz (x != 0)
    //
    // Everything built on these in generic (countl_zero, countl_one,
    // countr_zero, countr_one, bit_width, log2_floor) calls through Derived and
    // is inherited. 8/16-bit values zero-extend to unsigned int, so the
    // leading-zero count is offset by the extra width.
    //=============================================================================

    #if defined(VX_DETAIL_BIT_GCC_HAVE_CLZ_CTZ)

    static constexpr int countl_zero_nz_8(uint8_t x) noexcept
    {
        return __builtin_clz(x) - 24;
    }

    static constexpr int countl_zero_nz_16(uint16_t x) noexcept
    {
        return __builtin_clz(x) - 16;
    }

    static constexpr int countl_zero_nz_32(uint32_t x) noexcept
    {
        return __builtin_clz(x);
    }

    // The ll forms are used so the 64-bit versions are correct on LP64 and LLP64.
    static constexpr int countl_zero_nz_64(uint64_t x) noexcept
    {
        return __builtin_clzll(x);
    }

    static constexpr int countr_zero_nz_8(uint8_t x) noexcept
    {
        return __builtin_ctz(x);
    }

    static constexpr int countr_zero_nz_16(uint16_t x) noexcept
    {
        return __builtin_ctz(x);
    }

    static constexpr int countr_zero_nz_32(uint32_t x) noexcept
    {
        return __builtin_ctz(x);
    }

    static constexpr int countr_zero_nz_64(uint64_t x) noexcept
    {
        return __builtin_ctzll(x);
    }

    //-------------------------------------------------------------------------
    // bit_floor_nz (x != 0): 1 << log2_floor
    // Routed through Derived so a later arch layer's log2_floor is picked up.
    //-------------------------------------------------------------------------

    static constexpr uint8_t bit_floor_nz_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(1u << Derived::log2_floor_8(x));
    }

    static constexpr uint16_t bit_floor_nz_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(1u << Derived::log2_floor_16(x));
    }

    static constexpr uint32_t bit_floor_nz_32(uint32_t x) noexcept
    {
        return 1u << Derived::log2_floor_32(x);
    }

    static constexpr uint64_t bit_floor_nz_64(uint64_t x) noexcept
    {
        return 1ull << Derived::log2_floor_64(x);
    }

    //-------------------------------------------------------------------------
    // bit_floor
    //-------------------------------------------------------------------------

    static constexpr uint8_t bit_floor_8(uint8_t x) noexcept
    {
        return x == 0 ? static_cast<uint8_t>(0) : Derived::bit_floor_nz_8(x);
    }

    static constexpr uint16_t bit_floor_16(uint16_t x) noexcept
    {
        return x == 0 ? static_cast<uint16_t>(0) : Derived::bit_floor_nz_16(x);
    }

    static constexpr uint32_t bit_floor_32(uint32_t x) noexcept
    {
        return x == 0 ? 0u : Derived::bit_floor_nz_32(x);
    }

    static constexpr uint64_t bit_floor_64(uint64_t x) noexcept
    {
        return x == 0 ? 0ull : Derived::bit_floor_nz_64(x);
    }

    //-------------------------------------------------------------------------
    // bit_ceil_gt1 (x > 1): 2 << log2_floor(x - 1)
    // The shift wraps to 0 when the result is not representable, matching
    // the generic smear-and-add version.
    //-------------------------------------------------------------------------

    static constexpr uint8_t bit_ceil_gt1_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(2u << Derived::log2_floor_8(static_cast<uint8_t>(x - 1)));
    }

    static constexpr uint16_t bit_ceil_gt1_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(2u << Derived::log2_floor_16(static_cast<uint16_t>(x - 1)));
    }

    static constexpr uint32_t bit_ceil_gt1_32(uint32_t x) noexcept
    {
        return 2u << Derived::log2_floor_32(x - 1u);
    }

    static constexpr uint64_t bit_ceil_gt1_64(uint64_t x) noexcept
    {
        return 2ull << Derived::log2_floor_64(x - 1ull);
    }

    //-------------------------------------------------------------------------
    // bit_ceil (x <= 1 yields 1)
    //-------------------------------------------------------------------------

    static constexpr uint8_t bit_ceil_8(uint8_t x) noexcept
    {
        return x <= 1 ? static_cast<uint8_t>(1) : Derived::bit_ceil_gt1_8(x);
    }

    static constexpr uint16_t bit_ceil_16(uint16_t x) noexcept
    {
        return x <= 1 ? static_cast<uint16_t>(1) : Derived::bit_ceil_gt1_16(x);
    }

    static constexpr uint32_t bit_ceil_32(uint32_t x) noexcept
    {
        return x <= 1u ? 1u : Derived::bit_ceil_gt1_32(x);
    }

    static constexpr uint64_t bit_ceil_64(uint64_t x) noexcept
    {
        return x <= 1ull ? 1ull : Derived::bit_ceil_gt1_64(x);
    }

    #endif // VX_DETAIL_BIT_GCC_HAVE_CLZ_CTZ

    //=============================================================================
    // rotl / rotr (Clang only; r must be in [0, digits - 1])
    //=============================================================================

    #if defined(VX_DETAIL_BIT_GCC_HAVE_ROTATE)

    static constexpr uint8_t rotl_8(uint8_t x, unsigned int r) noexcept
    {
        return static_cast<uint8_t>(__builtin_rotateleft8(x, static_cast<unsigned char>(r)));
    }

    static constexpr uint16_t rotl_16(uint16_t x, unsigned int r) noexcept
    {
        return static_cast<uint16_t>(__builtin_rotateleft16(x, static_cast<unsigned short>(r)));
    }

    static constexpr uint32_t rotl_32(uint32_t x, unsigned int r) noexcept
    {
        return static_cast<uint32_t>(__builtin_rotateleft32(x, r));
    }

    static constexpr uint64_t rotl_64(uint64_t x, unsigned int r) noexcept
    {
        return static_cast<uint64_t>(__builtin_rotateleft64(x, r));
    }

    static constexpr uint8_t rotr_8(uint8_t x, unsigned int r) noexcept
    {
        return static_cast<uint8_t>(__builtin_rotateright8(x, static_cast<unsigned char>(r)));
    }

    static constexpr uint16_t rotr_16(uint16_t x, unsigned int r) noexcept
    {
        return static_cast<uint16_t>(__builtin_rotateright16(x, static_cast<unsigned short>(r)));
    }

    static constexpr uint32_t rotr_32(uint32_t x, unsigned int r) noexcept
    {
        return static_cast<uint32_t>(__builtin_rotateright32(x, r));
    }

    static constexpr uint64_t rotr_64(uint64_t x, unsigned int r) noexcept
    {
        return static_cast<uint64_t>(__builtin_rotateright64(x, r));
    }

    #endif
};

} // namespace detail
} // namespace bit
} // namespace vx

#endif // defined(VX_DETAIL_BIT_GCC_AVAILABLE)
