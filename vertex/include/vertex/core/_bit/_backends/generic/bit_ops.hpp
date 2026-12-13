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
    // rotl (total: r is taken modulo the bit width)
    //=============================================================================

    static constexpr uint8_t rotl_8(uint8_t x, unsigned int r) noexcept
    {
        r &= 7u;
        return static_cast<uint8_t>((static_cast<unsigned int>(x) << r) | (static_cast<unsigned int>(x) >> ((0u - r) & 7u)));
    }

    static constexpr uint16_t rotl_16(uint16_t x, unsigned int r) noexcept
    {
        r &= 15u;
        return static_cast<uint16_t>((static_cast<unsigned int>(x) << r) | (static_cast<unsigned int>(x) >> ((0u - r) & 15u)));
    }

    static constexpr uint32_t rotl_32(uint32_t x, unsigned int r) noexcept
    {
        r &= 31u;
        return (x << r) | (x >> ((0u - r) & 31u));
    }

    static constexpr uint64_t rotl_64(uint64_t x, unsigned int r) noexcept
    {
        r &= 63u;
        return (x << r) | (x >> ((0u - r) & 63u));
    }

    //=============================================================================
    // rotr (total; rotation right by r == rotation left by -r)
    //=============================================================================

    static constexpr uint8_t rotr_8(uint8_t x, unsigned int r) noexcept
    {
        return Derived::rotl_8(x, 0u - r);
    }

    static constexpr uint16_t rotr_16(uint16_t x, unsigned int r) noexcept
    {
        return Derived::rotl_16(x, 0u - r);
    }

    static constexpr uint32_t rotr_32(uint32_t x, unsigned int r) noexcept
    {
        return Derived::rotl_32(x, 0u - r);
    }

    static constexpr uint64_t rotr_64(uint64_t x, unsigned int r) noexcept
    {
        return Derived::rotl_64(x, 0u - r);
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
        return Derived::rotl_16(x, 8u);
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
    // bit_reverse (reverse the order of all bits)                [ARM RBIT]
    //
    // Swap adjacent bits, then pairs, then nibbles, then reverse the bytes.
    //=============================================================================

    static constexpr uint8_t bit_reverse_8(uint8_t x) noexcept
    {
        unsigned int v = x;
        v = ((v >> 1) & 0x55u) | ((v & 0x55u) << 1);
        v = ((v >> 2) & 0x33u) | ((v & 0x33u) << 2);
        v = ((v >> 4) & 0x0Fu) | ((v & 0x0Fu) << 4);
        return static_cast<uint8_t>(v);
    }

    static constexpr uint16_t bit_reverse_16(uint16_t x) noexcept
    {
        unsigned int v = x;
        v = ((v >> 1) & 0x5555u) | ((v & 0x5555u) << 1);
        v = ((v >> 2) & 0x3333u) | ((v & 0x3333u) << 2);
        v = ((v >> 4) & 0x0F0Fu) | ((v & 0x0F0Fu) << 4);
        return Derived::byteswap_16(static_cast<uint16_t>(v));
    }

    static constexpr uint32_t bit_reverse_32(uint32_t x) noexcept
    {
        x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1);
        x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);
        x = ((x >> 4) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4);
        return Derived::byteswap_32(x);
    }

    static constexpr uint64_t bit_reverse_64(uint64_t x) noexcept
    {
        x = ((x >> 1) & 0x5555555555555555ull) | ((x & 0x5555555555555555ull) << 1);
        x = ((x >> 2) & 0x3333333333333333ull) | ((x & 0x3333333333333333ull) << 2);
        x = ((x >> 4) & 0x0F0F0F0F0F0F0F0Full) | ((x & 0x0F0F0F0F0F0F0F0Full) << 4);
        return Derived::byteswap_64(x);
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
    // parity (true if an odd number of bits are set)
    //
    // XOR-fold down to a nibble, then look the answer up in a 16-bit table
    // (bit i of 0x6996 is the parity of i).                      [x86 PF]
    //=============================================================================

    static constexpr bool parity_8(uint8_t x) noexcept
    {
        unsigned int v = x;
        v ^= v >> 4;
        return ((0x6996u >> (v & 0xFu)) & 1u) != 0u;
    }

    static constexpr bool parity_16(uint16_t x) noexcept
    {
        unsigned int v = x;
        v ^= v >> 8;
        v ^= v >> 4;
        return ((0x6996u >> (v & 0xFu)) & 1u) != 0u;
    }

    static constexpr bool parity_32(uint32_t x) noexcept
    {
        x ^= x >> 16;
        x ^= x >> 8;
        x ^= x >> 4;
        return ((0x6996u >> (x & 0xFu)) & 1u) != 0u;
    }

    static constexpr bool parity_64(uint64_t x) noexcept
    {
        x ^= x >> 32;
        x ^= x >> 16;
        x ^= x >> 8;
        x ^= x >> 4;
        return ((0x6996u >> static_cast<unsigned int>(x & 0xFu)) & 1u) != 0u;
    }

    //=============================================================================
    // isolate_lsb (lowest set bit only; 0 -> 0)                  [BMI1 BLSI]
    //=============================================================================

    static constexpr uint8_t isolate_lsb_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(x & (0u - x));
    }

    static constexpr uint16_t isolate_lsb_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(x & (0u - x));
    }

    static constexpr uint32_t isolate_lsb_32(uint32_t x) noexcept
    {
        return x & (0u - x);
    }

    static constexpr uint64_t isolate_lsb_64(uint64_t x) noexcept
    {
        return x & (0ull - x);
    }

    //=============================================================================
    // clear_lsb (clear lowest set bit; 0 -> 0)                   [BMI1 BLSR]
    //=============================================================================

    static constexpr uint8_t clear_lsb_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(x & (x - 1u));
    }

    static constexpr uint16_t clear_lsb_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(x & (x - 1u));
    }

    static constexpr uint32_t clear_lsb_32(uint32_t x) noexcept
    {
        return x & (x - 1u);
    }

    static constexpr uint64_t clear_lsb_64(uint64_t x) noexcept
    {
        return x & (x - 1ull);
    }

    //=============================================================================
    // mask_through_lsb (ones from bit 0 through the lowest set bit; 0 -> all ones)
    //                                                            [BMI1 BLSMSK]
    //=============================================================================

    static constexpr uint8_t mask_through_lsb_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(x ^ (x - 1u));
    }

    static constexpr uint16_t mask_through_lsb_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(x ^ (x - 1u));
    }

    static constexpr uint32_t mask_through_lsb_32(uint32_t x) noexcept
    {
        return x ^ (x - 1u);
    }

    static constexpr uint64_t mask_through_lsb_64(uint64_t x) noexcept
    {
        return x ^ (x - 1ull);
    }

    //=============================================================================
    // mask_below_lsb (ones strictly below the lowest set bit; 0 -> all ones)
    //                                                            [BMI1 TZMSK]
    //=============================================================================

    static constexpr uint8_t mask_below_lsb_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(~static_cast<unsigned int>(x) & (x - 1u));
    }

    static constexpr uint16_t mask_below_lsb_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(~static_cast<unsigned int>(x) & (x - 1u));
    }

    static constexpr uint32_t mask_below_lsb_32(uint32_t x) noexcept
    {
        return ~x & (x - 1u);
    }

    static constexpr uint64_t mask_below_lsb_64(uint64_t x) noexcept
    {
        return ~x & (x - 1ull);
    }

    //=============================================================================
    // smear_right (propagate the highest set bit down to bit 0; 0 -> 0)
    //=============================================================================

    static constexpr uint8_t smear_right_8(uint8_t x) noexcept
    {
        x = static_cast<uint8_t>(x | (x >> 1));
        x = static_cast<uint8_t>(x | (x >> 2));
        x = static_cast<uint8_t>(x | (x >> 4));
        return x;
    }

    static constexpr uint16_t smear_right_16(uint16_t x) noexcept
    {
        x = static_cast<uint16_t>(x | (x >> 1));
        x = static_cast<uint16_t>(x | (x >> 2));
        x = static_cast<uint16_t>(x | (x >> 4));
        x = static_cast<uint16_t>(x | (x >> 8));
        return x;
    }

    static constexpr uint32_t smear_right_32(uint32_t x) noexcept
    {
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        return x;
    }

    static constexpr uint64_t smear_right_64(uint64_t x) noexcept
    {
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        x |= x >> 32;
        return x;
    }

    //=============================================================================
    // countl_zero_nz (x != 0; smear the highest set bit down, then popcount)
    //=============================================================================

    static constexpr int countl_zero_nz_8(uint8_t x) noexcept
    {
        return 8 - Derived::popcount_8(Derived::smear_right_8(x));
    }

    static constexpr int countl_zero_nz_16(uint16_t x) noexcept
    {
        return 16 - Derived::popcount_16(Derived::smear_right_16(x));
    }

    static constexpr int countl_zero_nz_32(uint32_t x) noexcept
    {
        return 32 - Derived::popcount_32(Derived::smear_right_32(x));
    }

    static constexpr int countl_zero_nz_64(uint64_t x) noexcept
    {
        return 64 - Derived::popcount_64(Derived::smear_right_64(x));
    }

    //=============================================================================
    // countl_one_nmax (x != all-ones, i.e. ~x != 0)
    //=============================================================================

    static constexpr int countl_one_nmax_8(uint8_t x) noexcept
    {
        return Derived::countl_zero_nz_8(static_cast<uint8_t>(~x));
    }

    static constexpr int countl_one_nmax_16(uint16_t x) noexcept
    {
        return Derived::countl_zero_nz_16(static_cast<uint16_t>(~x));
    }

    static constexpr int countl_one_nmax_32(uint32_t x) noexcept
    {
        return Derived::countl_zero_nz_32(static_cast<uint32_t>(~x));
    }

    static constexpr int countl_one_nmax_64(uint64_t x) noexcept
    {
        return Derived::countl_zero_nz_64(static_cast<uint64_t>(~x));
    }

    //=============================================================================
    // countr_zero_nz (x != 0; popcount of the mask below the lowest set bit)
    //=============================================================================

    static constexpr int countr_zero_nz_8(uint8_t x) noexcept
    {
        return Derived::popcount_8(Derived::mask_below_lsb_8(x));
    }

    static constexpr int countr_zero_nz_16(uint16_t x) noexcept
    {
        return Derived::popcount_16(Derived::mask_below_lsb_16(x));
    }

    static constexpr int countr_zero_nz_32(uint32_t x) noexcept
    {
        return Derived::popcount_32(Derived::mask_below_lsb_32(x));
    }

    static constexpr int countr_zero_nz_64(uint64_t x) noexcept
    {
        return Derived::popcount_64(Derived::mask_below_lsb_64(x));
    }

    //=============================================================================
    // countr_one_nmax (x != all-ones, i.e. ~x != 0)
    //=============================================================================

    static constexpr int countr_one_nmax_8(uint8_t x) noexcept
    {
        return Derived::countr_zero_nz_8(static_cast<uint8_t>(~x));
    }

    static constexpr int countr_one_nmax_16(uint16_t x) noexcept
    {
        return Derived::countr_zero_nz_16(static_cast<uint16_t>(~x));
    }

    static constexpr int countr_one_nmax_32(uint32_t x) noexcept
    {
        return Derived::countr_zero_nz_32(static_cast<uint32_t>(~x));
    }

    static constexpr int countr_one_nmax_64(uint64_t x) noexcept
    {
        return Derived::countr_zero_nz_64(static_cast<uint64_t>(~x));
    }

    //=============================================================================
    // has_single_bit_nz (x != 0)
    //=============================================================================

    static constexpr bool has_single_bit_nz_8(uint8_t x) noexcept
    {
        return Derived::clear_lsb_8(x) == 0;
    }

    static constexpr bool has_single_bit_nz_16(uint16_t x) noexcept
    {
        return Derived::clear_lsb_16(x) == 0;
    }

    static constexpr bool has_single_bit_nz_32(uint32_t x) noexcept
    {
        return Derived::clear_lsb_32(x) == 0;
    }

    static constexpr bool has_single_bit_nz_64(uint64_t x) noexcept
    {
        return Derived::clear_lsb_64(x) == 0;
    }

    //=============================================================================
    // has_single_bit
    //=============================================================================

    static constexpr bool has_single_bit_8(uint8_t x) noexcept
    {
        return x != 0 && Derived::has_single_bit_nz_8(x);
    }

    static constexpr bool has_single_bit_16(uint16_t x) noexcept
    {
        return x != 0 && Derived::has_single_bit_nz_16(x);
    }

    static constexpr bool has_single_bit_32(uint32_t x) noexcept
    {
        return x != 0 && Derived::has_single_bit_nz_32(x);
    }

    static constexpr bool has_single_bit_64(uint64_t x) noexcept
    {
        return x != 0 && Derived::has_single_bit_nz_64(x);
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
    // bit_width (number of bits needed to represent x; 0 -> 0)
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
    // log2_floor_nz (x != 0)
    //=============================================================================

    static constexpr int log2_floor_nz_8(uint8_t x) noexcept
    {
        return 7 - Derived::countl_zero_nz_8(x);
    }

    static constexpr int log2_floor_nz_16(uint16_t x) noexcept
    {
        return 15 - Derived::countl_zero_nz_16(x);
    }

    static constexpr int log2_floor_nz_32(uint32_t x) noexcept
    {
        return 31 - Derived::countl_zero_nz_32(x);
    }

    static constexpr int log2_floor_nz_64(uint64_t x) noexcept
    {
        return 63 - Derived::countl_zero_nz_64(x);
    }

    //=============================================================================
    // log2_floor (total: 0 -> 0)
    //=============================================================================

    static constexpr int log2_floor_8(uint8_t x) noexcept
    {
        return x == 0 ? 0 : Derived::log2_floor_nz_8(x);
    }

    static constexpr int log2_floor_16(uint16_t x) noexcept
    {
        return x == 0 ? 0 : Derived::log2_floor_nz_16(x);
    }

    static constexpr int log2_floor_32(uint32_t x) noexcept
    {
        return x == 0 ? 0 : Derived::log2_floor_nz_32(x);
    }

    static constexpr int log2_floor_64(uint64_t x) noexcept
    {
        return x == 0 ? 0 : Derived::log2_floor_nz_64(x);
    }

    //=============================================================================
    // log2_ceil_nz (x != 0; smallest k with 2^k >= x)
    //
    // Equal to bit_width(x - 1). x == 1 gives 0, so the inner call must be the
    // total bit_width, not a _nz primitive.
    //=============================================================================

    static constexpr int log2_ceil_nz_8(uint8_t x) noexcept
    {
        return Derived::bit_width_8(static_cast<uint8_t>(x - 1u));
    }

    static constexpr int log2_ceil_nz_16(uint16_t x) noexcept
    {
        return Derived::bit_width_16(static_cast<uint16_t>(x - 1u));
    }

    static constexpr int log2_ceil_nz_32(uint32_t x) noexcept
    {
        return Derived::bit_width_32(x - 1u);
    }

    static constexpr int log2_ceil_nz_64(uint64_t x) noexcept
    {
        return Derived::bit_width_64(x - 1ull);
    }

    //=============================================================================
    // log2_ceil (total: 0 -> 0)
    //=============================================================================

    static constexpr int log2_ceil_8(uint8_t x) noexcept
    {
        return x == 0 ? 0 : Derived::log2_ceil_nz_8(x);
    }

    static constexpr int log2_ceil_16(uint16_t x) noexcept
    {
        return x == 0 ? 0 : Derived::log2_ceil_nz_16(x);
    }

    static constexpr int log2_ceil_32(uint32_t x) noexcept
    {
        return x == 0 ? 0 : Derived::log2_ceil_nz_32(x);
    }

    static constexpr int log2_ceil_64(uint64_t x) noexcept
    {
        return x == 0 ? 0 : Derived::log2_ceil_nz_64(x);
    }

    //=============================================================================
    // bit_floor_nz (x != 0)
    //
    // This is the primitive. A backend with a fast clz can override it as
    // (1 << log2_floor_nz(x)); bit_floor then picks that up.
    //=============================================================================

    static constexpr uint8_t bit_floor_nz_8(uint8_t x) noexcept
    {
        x = Derived::smear_right_8(x);
        return static_cast<uint8_t>(x ^ (x >> 1));
    }

    static constexpr uint16_t bit_floor_nz_16(uint16_t x) noexcept
    {
        x = Derived::smear_right_16(x);
        return static_cast<uint16_t>(x ^ (x >> 1));
    }

    static constexpr uint32_t bit_floor_nz_32(uint32_t x) noexcept
    {
        x = Derived::smear_right_32(x);
        return x ^ (x >> 1);
    }

    static constexpr uint64_t bit_floor_nz_64(uint64_t x) noexcept
    {
        x = Derived::smear_right_64(x);
        return x ^ (x >> 1);
    }

    //=============================================================================
    // bit_floor (total: 0 -> 0)
    //=============================================================================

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

    //=============================================================================
    // bit_ceil_nz (x != 0; wraps to 0 if the result is not representable)
    //=============================================================================

    static constexpr uint8_t bit_ceil_nz_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(Derived::smear_right_8(static_cast<uint8_t>(x - 1u)) + 1u);
    }

    static constexpr uint16_t bit_ceil_nz_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(Derived::smear_right_16(static_cast<uint16_t>(x - 1u)) + 1u);
    }

    static constexpr uint32_t bit_ceil_nz_32(uint32_t x) noexcept
    {
        return Derived::smear_right_32(x - 1u) + 1u;
    }

    static constexpr uint64_t bit_ceil_nz_64(uint64_t x) noexcept
    {
        return Derived::smear_right_64(x - 1ull) + 1ull;
    }

    //=============================================================================
    // bit_ceil (total: 0 -> 1, 1 -> 1)
    //=============================================================================

    static constexpr uint8_t bit_ceil_8(uint8_t x) noexcept
    {
        return x == 0 ? static_cast<uint8_t>(1) : Derived::bit_ceil_nz_8(x);
    }

    static constexpr uint16_t bit_ceil_16(uint16_t x) noexcept
    {
        return x == 0 ? static_cast<uint16_t>(1) : Derived::bit_ceil_nz_16(x);
    }

    static constexpr uint32_t bit_ceil_32(uint32_t x) noexcept
    {
        return x == 0u ? 1u : Derived::bit_ceil_nz_32(x);
    }

    static constexpr uint64_t bit_ceil_64(uint64_t x) noexcept
    {
        return x == 0ull ? 1ull : Derived::bit_ceil_nz_64(x);
    }
};

} // namespace detail
} // namespace bit
} // namespace vx
