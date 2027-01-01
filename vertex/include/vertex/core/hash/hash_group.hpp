#pragma once

// Control bytes of the flat hash table, and the code that looks at several at once.

#include "vertex/config/endian.hpp"
#include "vertex/config/simd.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/types.hpp"

#if defined(VX_SIMD_X86) && (VX_SIMD_X86 >= VX_SIMD_X86_SSE2_VERSION)
    #define VX_DETAIL_HASH_SSE2 1
    #include <emmintrin.h>
#else
    #define VX_DETAIL_HASH_SSE2 0
#endif

namespace vx {
namespace detail {

//=========================================================================
// control bytes
//=========================================================================

// One byte per slot. The portable group below relies on the bit patterns.
//   0xxxxxxx   full, with 7 bits of the hash
//   10000000   empty
//   11111110   deleted: was full, and lookups must continue past it
//   11111111   sentinel: one past the last slot
using ctrl_t = int8_t;

constexpr ctrl_t ctrl_empty = -128;
constexpr ctrl_t ctrl_deleted = -2;
constexpr ctrl_t ctrl_sentinel = -1;

constexpr bool ctrl_is_full(ctrl_t c) noexcept
{
    return c >= 0;
}

constexpr bool ctrl_is_free(ctrl_t c) noexcept // empty or deleted
{
    return c < ctrl_sentinel;
}

// What a table without an allocation points at. Never written to.
alignas(16) inline constexpr ctrl_t ctrl_empty_table[16] = {
    ctrl_sentinel, ctrl_empty, ctrl_empty, ctrl_empty,
    ctrl_empty, ctrl_empty, ctrl_empty, ctrl_empty,
    ctrl_empty, ctrl_empty, ctrl_empty, ctrl_empty,
    ctrl_empty, ctrl_empty, ctrl_empty, ctrl_empty
};

//=========================================================================
// lane mask
//=========================================================================

// One bit per matching byte of a group. Bits are (1 << Shift) apart, and the top
// Unused bits of the word are always 0.
template <typename Word, int Shift, size_t Unused = 0>
struct lane_mask
{
    Word bits;

    explicit operator bool() const noexcept
    {
        return bits != 0;
    }

    // the first match. There must be one.
    size_t first() const noexcept
    {
        return static_cast<size_t>(bit::countr_zero_nz(bits)) >> Shift;
    }

    // number of bytes after the last match. There must be one.
    size_t after_last() const noexcept
    {
        return (static_cast<size_t>(bit::countl_zero_nz(bits)) - Unused) >> Shift;
    }

    void remove_first() noexcept
    {
        bits &= bits - 1;
    }
};

//=========================================================================
// group
//=========================================================================

#if VX_DETAIL_HASH_SSE2

// 16 bytes at a time
struct ctrl_group
{
    static constexpr size_t width = 16;
    using mask = lane_mask<uint32_t, 0, 16>;

    __m128i bytes;

    explicit ctrl_group(const ctrl_t* p) noexcept
        : bytes(_mm_loadu_si128(reinterpret_cast<const __m128i*>(p)))
    {}

    static mask to_mask(__m128i m) noexcept
    {
        return { static_cast<uint32_t>(_mm_movemask_epi8(m)) };
    }

    mask match(ctrl_t c) const noexcept
    {
        return to_mask(_mm_cmpeq_epi8(bytes, _mm_set1_epi8(static_cast<char>(c))));
    }

    mask match_empty() const noexcept
    {
        return match(ctrl_empty);
    }

    mask match_free() const noexcept
    {
        return to_mask(_mm_cmplt_epi8(bytes, _mm_set1_epi8(ctrl_sentinel)));
    }

    mask match_full_or_sentinel() const noexcept
    {
        return to_mask(_mm_cmpgt_epi8(bytes, _mm_set1_epi8(ctrl_deleted)));
    }
};

#else

// 8 bytes at a time in a normal register
struct ctrl_group
{
    static constexpr size_t width = 8;
    using mask = lane_mask<uint64_t, 3>;

    static constexpr uint64_t lsb = 0x0101010101010101ull;
    static constexpr uint64_t msb = 0x8080808080808080ull;

    uint64_t bytes;

    explicit ctrl_group(const ctrl_t* p) noexcept
    {
        mem::copy(&bytes, p, sizeof(bytes));
    #if VX_ENDIAN_ORDER_NATIVE == VX_ENDIAN_ORDER_BIG
        bytes = bit::byteswap(bytes);
    #endif
    }

    // c must be the value of a full slot. Can also report a full slot with another
    // value, which the key comparison sorts out.
    mask match(ctrl_t c) const noexcept
    {
        const uint64_t x = bytes ^ (lsb * static_cast<uint8_t>(c));
        return { (x - lsb) & ~x & msb };
    }

    mask match_empty() const noexcept // bit 7 set, bit 1 clear
    {
        return { bytes & ~(bytes << 6) & msb };
    }

    mask match_free() const noexcept // bit 7 set, bit 0 clear
    {
        return { bytes & ~(bytes << 7) & msb };
    }

    mask match_full_or_sentinel() const noexcept // bit 7 clear, or bit 0 set
    {
        return { (~bytes | (bytes << 7)) & msb };
    }
};

#endif

} // namespace detail
} // namespace vx
