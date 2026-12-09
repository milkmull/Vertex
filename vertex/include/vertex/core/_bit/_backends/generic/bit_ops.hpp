#pragma once

#include "vertex/config/types.hpp"
#include "vertex/core/memory.hpp"

namespace vx {
namespace bit {
namespace detail {

template <typename Derived>
struct bit_ops_generic
{
    //=============================================================================
    // bit_cast
    //=============================================================================

    template <typename To, typename From>
    static To bit_cast(const From& src) noexcept
    {
        To dst;
        mem::copy(&dst, &src, sizeof(To));
        return dst;
    }

    //=============================================================================
    // byteswap
    //=============================================================================

    static constexpr uint8_t byteswap_8(uint8_t x) noexcept
    {
        return x;
    }

    static constexpr uint16_t byteswap_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>((x << 8) | (x >> 8));
    }

    static constexpr uint32_t byteswap_32(uint32_t x) noexcept
    {
        return (x << 24) | ((x << 8) & 0x00FF0000u) | ((x >> 8) & 0x0000FF00u) | (x >> 24);
    }

    static constexpr uint64_t byteswap_64(uint64_t x) noexcept
    {
        x = ((x & 0x00000000FFFFFFFFull) << 32) | ((x & 0xFFFFFFFF00000000ull) >> 32);
        x = ((x & 0x0000FFFF0000FFFFull) << 16) | ((x & 0xFFFF0000FFFF0000ull) >> 16);
        x = ((x & 0x00FF00FF00FF00FFull) << 8) | ((x & 0xFF00FF00FF00FF00ull) >> 8);
        return x;
    }

    //=============================================================================
    // popcount (SWAR)
    //=============================================================================

    static constexpr int popcount_8(uint8_t x) noexcept
    {
        x = static_cast<uint8_t>(x - ((x >> 1) & 0x55u));
        x = static_cast<uint8_t>((x & 0x33u) + ((x >> 2) & 0x33u));
        return (x + (x >> 4)) & 0x0F;
    }

    static constexpr int popcount_16(uint16_t x) noexcept
    {
        x = static_cast<uint16_t>(x - ((x >> 1) & 0x5555u));
        x = static_cast<uint16_t>((x & 0x3333u) + ((x >> 2) & 0x3333u));
        x = static_cast<uint16_t>((x + (x >> 4)) & 0x0F0Fu);
        return (x + (x >> 8)) & 0x1F;
    }

    static constexpr int popcount_32(uint32_t x) noexcept
    {
        x = x - ((x >> 1) & 0x55555555u);
        x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
        x = (x + (x >> 4)) & 0x0F0F0F0Fu;
        return static_cast<int>((x * 0x01010101u) >> 24);
    }

    static constexpr int popcount_64(uint64_t x) noexcept
    {
        x = x - ((x >> 1) & 0x5555555555555555ull);
        x = (x & 0x3333333333333333ull) + ((x >> 2) & 0x3333333333333333ull);
        x = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0Full;
        return static_cast<int>((x * 0x0101010101010101ull) >> 56);
    }

    //=============================================================================
    // countl_zero_nz (smear the highest set bit downward, then popcount)
    //=============================================================================

    static constexpr int countl_zero_nz_8(uint8_t x) noexcept
    {
        x = static_cast<uint8_t>(x | (x >> 1));
        x = static_cast<uint8_t>(x | (x >> 2));
        x = static_cast<uint8_t>(x | (x >> 4));
        return 8 - Derived::popcount_8(x);
    }

    static constexpr int countl_zero_nz_16(uint16_t x) noexcept
    {
        x = static_cast<uint16_t>(x | (x >> 1));
        x = static_cast<uint16_t>(x | (x >> 2));
        x = static_cast<uint16_t>(x | (x >> 4));
        x = static_cast<uint16_t>(x | (x >> 8));
        return 16 - Derived::popcount_16(x);
    }

    static constexpr int countl_zero_nz_32(uint32_t x) noexcept
    {
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        return 32 - Derived::popcount_32(x);
    }

    static constexpr int countl_zero_nz_64(uint64_t x) noexcept
    {
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        x |= x >> 32;
        return 64 - Derived::popcount_64(x);
    }

    //=============================================================================
    // countl_one_nz (x != all-ones, i.e. ~x != 0)
    //=============================================================================

    static constexpr int countl_one_nz_8(uint8_t x) noexcept
    {
        return Derived::countl_zero_nz_8(static_cast<uint8_t>(~x));
    }

    static constexpr int countl_one_nz_16(uint16_t x) noexcept
    {
        return Derived::countl_zero_nz_16(static_cast<uint16_t>(~x));
    }

    static constexpr int countl_one_nz_32(uint32_t x) noexcept
    {
        return Derived::countl_zero_nz_32(static_cast<uint32_t>(~x));
    }

    static constexpr int countl_one_nz_64(uint64_t x) noexcept
    {
        return Derived::countl_zero_nz_64(static_cast<uint64_t>(~x));
    }

    //=============================================================================
    // countr_zero_nz (popcount of the mask below the lowest set bit)
    //=============================================================================

    static constexpr int countr_zero_nz_8(uint8_t x) noexcept
    {
        return Derived::popcount_8(static_cast<uint8_t>(~x & (x - 1)));
    }

    static constexpr int countr_zero_nz_16(uint16_t x) noexcept
    {
        return Derived::popcount_16(static_cast<uint16_t>(~x & (x - 1)));
    }

    static constexpr int countr_zero_nz_32(uint32_t x) noexcept
    {
        return Derived::popcount_32(~x & (x - 1u));
    }

    static constexpr int countr_zero_nz_64(uint64_t x) noexcept
    {
        return Derived::popcount_64(~x & (x - 1ull));
    }

    //=============================================================================
    // countr_one_nz (x != all-ones, i.e. ~x != 0)
    //=============================================================================

    static constexpr int countr_one_nz_8(uint8_t x) noexcept
    {
        return Derived::countr_zero_nz_8(static_cast<uint8_t>(~x));
    }

    static constexpr int countr_one_nz_16(uint16_t x) noexcept
    {
        return Derived::countr_zero_nz_16(static_cast<uint16_t>(~x));
    }

    static constexpr int countr_one_nz_32(uint32_t x) noexcept
    {
        return Derived::countr_zero_nz_32(static_cast<uint32_t>(~x));
    }

    static constexpr int countr_one_nz_64(uint64_t x) noexcept
    {
        return Derived::countr_zero_nz_64(static_cast<uint64_t>(~x));
    }

    //=============================================================================
    // has_single_bit_nz (x != 0)
    //=============================================================================

    static constexpr bool has_single_bit_nz_8(uint8_t x) noexcept
    {
        return (x & (x - 1)) == 0;
    }

    static constexpr bool has_single_bit_nz_16(uint16_t x) noexcept
    {
        return (x & (x - 1)) == 0;
    }

    static constexpr bool has_single_bit_nz_32(uint32_t x) noexcept
    {
        return (x & (x - 1u)) == 0u;
    }

    static constexpr bool has_single_bit_nz_64(uint64_t x) noexcept
    {
        return (x & (x - 1ull)) == 0ull;
    }

    //=============================================================================
    // has_single_bit
    //=============================================================================

    static constexpr bool has_single_bit_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(x ^ (x - 1)) > static_cast<uint8_t>(x - 1);
    }

    static constexpr bool has_single_bit_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(x ^ (x - 1)) > static_cast<uint16_t>(x - 1);
    }

    static constexpr bool has_single_bit_32(uint32_t x) noexcept
    {
        return (x ^ (x - 1u)) > (x - 1u);
    }

    static constexpr bool has_single_bit_64(uint64_t x) noexcept
    {
        return (x ^ (x - 1ull)) > (x - 1ull);
    }

    //=============================================================================
    // countl_zero
    //=============================================================================

    static constexpr int countl_zero_8(uint8_t x) noexcept
    {
        return x == 0 ? 8 : Derived::countl_zero_nz_8(x);
    }

    static constexpr int countl_zero_16(uint16_t x) noexcept
    {
        return x == 0 ? 16 : Derived::countl_zero_nz_16(x);
    }

    static constexpr int countl_zero_32(uint32_t x) noexcept
    {
        return x == 0 ? 32 : Derived::countl_zero_nz_32(x);
    }

    static constexpr int countl_zero_64(uint64_t x) noexcept
    {
        return x == 0 ? 64 : Derived::countl_zero_nz_64(x);
    }

    //=============================================================================
    // countl_one
    //=============================================================================

    static constexpr int countl_one_8(uint8_t x) noexcept
    {
        return Derived::countl_zero_8(static_cast<uint8_t>(~x));
    }

    static constexpr int countl_one_16(uint16_t x) noexcept
    {
        return Derived::countl_zero_16(static_cast<uint16_t>(~x));
    }

    static constexpr int countl_one_32(uint32_t x) noexcept
    {
        return Derived::countl_zero_32(static_cast<uint32_t>(~x));
    }

    static constexpr int countl_one_64(uint64_t x) noexcept
    {
        return Derived::countl_zero_64(static_cast<uint64_t>(~x));
    }

    //=============================================================================
    // countr_zero
    //=============================================================================

    static constexpr int countr_zero_8(uint8_t x) noexcept
    {
        return x == 0 ? 8 : Derived::countr_zero_nz_8(x);
    }

    static constexpr int countr_zero_16(uint16_t x) noexcept
    {
        return x == 0 ? 16 : Derived::countr_zero_nz_16(x);
    }

    static constexpr int countr_zero_32(uint32_t x) noexcept
    {
        return x == 0 ? 32 : Derived::countr_zero_nz_32(x);
    }

    static constexpr int countr_zero_64(uint64_t x) noexcept
    {
        return x == 0 ? 64 : Derived::countr_zero_nz_64(x);
    }

    //=============================================================================
    // countr_one
    //=============================================================================

    static constexpr int countr_one_8(uint8_t x) noexcept
    {
        return Derived::countr_zero_8(static_cast<uint8_t>(~x));
    }

    static constexpr int countr_one_16(uint16_t x) noexcept
    {
        return Derived::countr_zero_16(static_cast<uint16_t>(~x));
    }

    static constexpr int countr_one_32(uint32_t x) noexcept
    {
        return Derived::countr_zero_32(static_cast<uint32_t>(~x));
    }

    static constexpr int countr_one_64(uint64_t x) noexcept
    {
        return Derived::countr_zero_64(static_cast<uint64_t>(~x));
    }

    //=============================================================================
    // bit_width
    //=============================================================================

    static constexpr int bit_width_8(uint8_t x) noexcept
    {
        return 8 - Derived::countl_zero_8(x);
    }

    static constexpr int bit_width_16(uint16_t x) noexcept
    {
        return 16 - Derived::countl_zero_16(x);
    }

    static constexpr int bit_width_32(uint32_t x) noexcept
    {
        return 32 - Derived::countl_zero_32(x);
    }

    static constexpr int bit_width_64(uint64_t x) noexcept
    {
        return 64 - Derived::countl_zero_64(x);
    }

    //=============================================================================
    // log2_floor (x != 0)
    //=============================================================================

    static constexpr int log2_floor_8(uint8_t x) noexcept
    {
        return 7 - Derived::countl_zero_nz_8(x);
    }

    static constexpr int log2_floor_16(uint16_t x) noexcept
    {
        return 15 - Derived::countl_zero_nz_16(x);
    }

    static constexpr int log2_floor_32(uint32_t x) noexcept
    {
        return 31 - Derived::countl_zero_nz_32(x);
    }

    static constexpr int log2_floor_64(uint64_t x) noexcept
    {
        return 63 - Derived::countl_zero_nz_64(x);
    }

    //=============================================================================
    // bit_floor_nz (x != 0)
    //=============================================================================

    static constexpr uint8_t bit_floor_nz_8(uint8_t x) noexcept
    {
        return Derived::bit_floor_8(x);
    }

    static constexpr uint16_t bit_floor_nz_16(uint16_t x) noexcept
    {
        return Derived::bit_floor_16(x);
    }

    static constexpr uint32_t bit_floor_nz_32(uint32_t x) noexcept
    {
        return Derived::bit_floor_32(x);
    }

    static constexpr uint64_t bit_floor_nz_64(uint64_t x) noexcept
    {
        return Derived::bit_floor_64(x);
    }

    //=============================================================================
    // bit_floor
    //=============================================================================

    static constexpr uint8_t bit_floor_8(uint8_t x) noexcept
    {
        x = static_cast<uint8_t>(x | (x >> 1));
        x = static_cast<uint8_t>(x | (x >> 2));
        x = static_cast<uint8_t>(x | (x >> 4));
        return static_cast<uint8_t>(x ^ (x >> 1));
    }

    static constexpr uint16_t bit_floor_16(uint16_t x) noexcept
    {
        x = static_cast<uint16_t>(x | (x >> 1));
        x = static_cast<uint16_t>(x | (x >> 2));
        x = static_cast<uint16_t>(x | (x >> 4));
        x = static_cast<uint16_t>(x | (x >> 8));
        return static_cast<uint16_t>(x ^ (x >> 1));
    }

    static constexpr uint32_t bit_floor_32(uint32_t x) noexcept
    {
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        return x ^ (x >> 1);
    }

    static constexpr uint64_t bit_floor_64(uint64_t x) noexcept
    {
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        x |= x >> 32;
        return x ^ (x >> 1);
    }

    //=============================================================================
    // bit_ceil_gt1 (x > 1)
    //=============================================================================

    static constexpr uint8_t bit_ceil_gt1_8(uint8_t x) noexcept
    {
        x = static_cast<uint8_t>(x - 1);
        x = static_cast<uint8_t>(x | (x >> 1));
        x = static_cast<uint8_t>(x | (x >> 2));
        x = static_cast<uint8_t>(x | (x >> 4));
        return static_cast<uint8_t>(x + 1);
    }

    static constexpr uint16_t bit_ceil_gt1_16(uint16_t x) noexcept
    {
        x = static_cast<uint16_t>(x - 1);
        x = static_cast<uint16_t>(x | (x >> 1));
        x = static_cast<uint16_t>(x | (x >> 2));
        x = static_cast<uint16_t>(x | (x >> 4));
        x = static_cast<uint16_t>(x | (x >> 8));
        return static_cast<uint16_t>(x + 1);
    }

    static constexpr uint32_t bit_ceil_gt1_32(uint32_t x) noexcept
    {
        x -= 1u;
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        return x + 1u;
    }

    static constexpr uint64_t bit_ceil_gt1_64(uint64_t x) noexcept
    {
        x -= 1ull;
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        x |= x >> 32;
        return x + 1ull;
    }

    //=============================================================================
    // bit_ceil
    //=============================================================================

    static constexpr uint8_t bit_ceil_8(uint8_t x) noexcept
    {
        x = static_cast<uint8_t>(x - (x != 0));
        x = static_cast<uint8_t>(x | (x >> 1));
        x = static_cast<uint8_t>(x | (x >> 2));
        x = static_cast<uint8_t>(x | (x >> 4));
        return static_cast<uint8_t>(x + 1);
    }

    static constexpr uint16_t bit_ceil_16(uint16_t x) noexcept
    {
        x = static_cast<uint16_t>(x - (x != 0));
        x = static_cast<uint16_t>(x | (x >> 1));
        x = static_cast<uint16_t>(x | (x >> 2));
        x = static_cast<uint16_t>(x | (x >> 4));
        x = static_cast<uint16_t>(x | (x >> 8));
        return static_cast<uint16_t>(x + 1);
    }

    static constexpr uint32_t bit_ceil_32(uint32_t x) noexcept
    {
        x -= static_cast<uint32_t>(x != 0);
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        return x + 1u;
    }

    static constexpr uint64_t bit_ceil_64(uint64_t x) noexcept
    {
        x -= static_cast<uint64_t>(x != 0);
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        x |= x >> 32;
        return x + 1ull;
    }

    //=============================================================================
    // rotl (r must be in [0, digits - 1])
    //=============================================================================

    static constexpr uint8_t rotl_8(uint8_t x, unsigned int r) noexcept
    {
        return static_cast<uint8_t>((x << r) | (x >> ((0u - r) & 7u)));
    }

    static constexpr uint16_t rotl_16(uint16_t x, unsigned int r) noexcept
    {
        return static_cast<uint16_t>((x << r) | (x >> ((0u - r) & 15u)));
    }

    static constexpr uint32_t rotl_32(uint32_t x, unsigned int r) noexcept
    {
        return (x << r) | (x >> ((0u - r) & 31u));
    }

    static constexpr uint64_t rotl_64(uint64_t x, unsigned int r) noexcept
    {
        return (x << r) | (x >> ((0u - r) & 63u));
    }

    //=============================================================================
    // rotr (r must be in [0, digits - 1])
    //=============================================================================

    static constexpr uint8_t rotr_8(uint8_t x, unsigned int r) noexcept
    {
        return static_cast<uint8_t>((x >> r) | (x << ((0u - r) & 7u)));
    }

    static constexpr uint16_t rotr_16(uint16_t x, unsigned int r) noexcept
    {
        return static_cast<uint16_t>((x >> r) | (x << ((0u - r) & 15u)));
    }

    static constexpr uint32_t rotr_32(uint32_t x, unsigned int r) noexcept
    {
        return (x >> r) | (x << ((0u - r) & 31u));
    }

    static constexpr uint64_t rotr_64(uint64_t x, unsigned int r) noexcept
    {
        return (x >> r) | (x << ((0u - r) & 63u));
    }
};

} // namespace detail
} // namespace bit
} // namespace vx
