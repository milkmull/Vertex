#pragma once

#include "vertex/config/types.hpp"
#include "vertex/core/_bit/_backends/msvc/caps.hpp"
#include "vertex/core/_bit/_backends/msvc/intrinsics.hpp"

// Every hook below is gated by the macro it calls, so a missing intrinsic
// falls through to the generic layer. The macros do the argument casts and the
// shift-count masking; the functions only select them.
//
// 64-bit functions: where there is no native 64-bit form, the function is split
// into hi/lo halves over the 32-bit form, but only where that is faster than
// the generic fallback (a smear or binary search). That is the case for the
// scan based functions (log2_floor_nz, countl_zero_nz, countr_zero_nz), which
// are a single instruction per half. The split calls through Derived so each
// half resolves to the most specific 32-bit implementation.
//
// Popcount has no split: the only 32-bit hardware popcount is on ARM64, which
// also has the 64-bit one, so a split would just be two generic SWAR counts.
// The total clz/ctz forms have no hook here either: they exist natively only
// on ARM64 (where the 64-bit form exists too), and elsewhere the generic
// `x == 0 ? width : nz` already routes through the split _nz_64 below.

namespace vx {
namespace bit {
namespace detail {

template <typename Base, typename Derived>
struct bit_ops_msvc : public Base
{
    //=========================================================================
    // bit_cast
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_BIT_CAST)

    template <typename To, typename From>
    static constexpr To bit_cast(const From& src) noexcept
    {
        return VX_DETAIL_BIT_MSVC_BIT_CAST(To, src);
    }

#endif

    //=========================================================================
    // byteswap (byteswap_8 is the identity and stays generic)
    //
    // _byteswap_uint64 exists on 32-bit x86 too (two BSWAPs), so there is no
    // split here.
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_BYTESWAP_16)

    static inline uint16_t byteswap_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_BYTESWAP_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_BYTESWAP_32)

    static inline uint32_t byteswap_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_BYTESWAP_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_BYTESWAP_64)

    static inline uint64_t byteswap_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_BYTESWAP_64(x);
    }

#endif

    //=========================================================================
    // rotates (total: the count is masked to the bit width in the macro)
    //
    // rotr is overridden too: generic rotr is rotl(0 - r), an extra negate.
    // _rotl64/_rotr64 exist on 32-bit targets, so there is no split here.
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_ROTL_8)

    static inline uint8_t rotl_8(uint8_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_MSVC_ROTL_8(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_ROTL_16)

    static inline uint16_t rotl_16(uint16_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_MSVC_ROTL_16(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_ROTL_32)

    static inline uint32_t rotl_32(uint32_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_MSVC_ROTL_32(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_ROTL_64)

    static inline uint64_t rotl_64(uint64_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_MSVC_ROTL_64(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_ROTR_8)

    static inline uint8_t rotr_8(uint8_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_MSVC_ROTR_8(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_ROTR_16)

    static inline uint16_t rotr_16(uint16_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_MSVC_ROTR_16(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_ROTR_32)

    static inline uint32_t rotr_32(uint32_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_MSVC_ROTR_32(x, r);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_ROTR_64)

    static inline uint64_t rotr_64(uint64_t x, unsigned int r) noexcept
    {
        return VX_DETAIL_BIT_MSVC_ROTR_64(x, r);
    }

#endif

    //=========================================================================
    // popcount (ARM64 only: _CountOneBits / _CountOneBits64, no 8/16-bit form)
    //
    // Everywhere else the generic SWAR version is inherited. No 32-bit split:
    // see the note at the top.
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_POPCOUNT_8)

    static inline int popcount_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_POPCOUNT_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_POPCOUNT_16)

    static inline int popcount_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_POPCOUNT_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_POPCOUNT_32)

    static inline int popcount_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_POPCOUNT_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_POPCOUNT_64)

    static inline int popcount_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_POPCOUNT_64(x);
    }

#endif

    //=========================================================================
    // log2_floor_nz (x != 0): the scan result is the answer
    //
    // 8/16-bit inputs are zero-extended, which leaves the index unchanged.
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_8)

    static inline int log2_floor_nz_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_16)

    static inline int log2_floor_nz_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_32)

    static inline int log2_floor_nz_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_64)

    static inline int log2_floor_nz_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_64(x);
    }

#elif defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_32)

    // 32-bit target: split into halves over the 32-bit scan.
    static inline int log2_floor_nz_64(uint64_t x) noexcept
    {
        const uint32_t hi = static_cast<uint32_t>(x >> 32);
        return hi != 0 ? 32 + Derived::log2_floor_nz_32(hi) : Derived::log2_floor_nz_32(static_cast<uint32_t>(x));
    }

#endif

    //=========================================================================
    // countl_zero_nz (x != 0) / countl_zero
    //
    // ARM64 has a zero-safe CLZ, so one instruction serves both forms and the
    // total macros exist only there. Everywhere else the nz form is
    // (width - 1) - scan and the total form stays generic (x == 0 ? width : nz).
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_8)

    static inline int countl_zero_nz_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_16)

    static inline int countl_zero_nz_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_32)

    static inline int countl_zero_nz_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_64)

    static inline int countl_zero_nz_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_64(x);
    }

#elif defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_NZ_32)

    // 32-bit target: split into halves over the 32-bit scan.
    static inline int countl_zero_nz_64(uint64_t x) noexcept
    {
        const uint32_t hi = static_cast<uint32_t>(x >> 32);
        return hi != 0 ? Derived::countl_zero_nz_32(hi) : 32 + Derived::countl_zero_nz_32(static_cast<uint32_t>(x));
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_8)

    static inline int countl_zero_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTL_ZERO_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_16)

    static inline int countl_zero_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTL_ZERO_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_32)

    static inline int countl_zero_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTL_ZERO_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTL_ZERO_64)

    static inline int countl_zero_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTL_ZERO_64(x);
    }

#endif

    //=========================================================================
    // countr_zero_nz (x != 0) / countr_zero
    //
    // _BitScanForward already returns the count, so it serves every target
    // (on ARM64 it lowers to RBIT + CLZ). There is no zero-safe native form, so
    // the total functions stay generic (x == 0 ? width : nz).
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_8)

    static inline int countr_zero_nz_8(uint8_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_8(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_16)

    static inline int countr_zero_nz_16(uint16_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_16(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_32)

    static inline int countr_zero_nz_32(uint32_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_32(x);
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_64)

    static inline int countr_zero_nz_64(uint64_t x) noexcept
    {
        return VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_64(x);
    }

#elif defined(VX_DETAIL_BIT_MSVC_COUNTR_ZERO_NZ_32)

    // 32-bit target: split into halves over the 32-bit scan.
    static inline int countr_zero_nz_64(uint64_t x) noexcept
    {
        const uint32_t lo = static_cast<uint32_t>(x);
        return lo != 0 ? Derived::countr_zero_nz_32(lo) : 32 + Derived::countr_zero_nz_32(static_cast<uint32_t>(x >> 32));
    }

#endif

    //=========================================================================
    // bit_floor_nz / bit_ceil_nz (x != 0)
    //
    // The generic versions smear the highest bit down (about 12 ops for 32
    // bits, a serial chain). With a scan they are one scan plus a shift, so
    // they are overridden per width wherever log2_floor_nz is. The totals
    // (bit_floor / bit_ceil) only call these, so they pick this up.
    //
    // bit_ceil_nz is 1 for x == 1 and 2 << log2_floor(x - 1) otherwise. The
    // shifted value is unsigned, so an unrepresentable result wraps to 0 like
    // the generic version (8/16-bit: the shift is in unsigned int and the
    // narrowing cast wraps it).
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_8)

    static inline uint8_t bit_floor_nz_8(uint8_t x) noexcept
    {
        return static_cast<uint8_t>(1u << Derived::log2_floor_nz_8(x));
    }

    static inline uint8_t bit_ceil_nz_8(uint8_t x) noexcept
    {
        const unsigned int m = x - 1u;
        return m == 0u ? static_cast<uint8_t>(1) : static_cast<uint8_t>(2u << Derived::log2_floor_nz_8(static_cast<uint8_t>(m)));
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_16)

    static inline uint16_t bit_floor_nz_16(uint16_t x) noexcept
    {
        return static_cast<uint16_t>(1u << Derived::log2_floor_nz_16(x));
    }

    static inline uint16_t bit_ceil_nz_16(uint16_t x) noexcept
    {
        const unsigned int m = x - 1u;
        return m == 0u ? static_cast<uint16_t>(1) : static_cast<uint16_t>(2u << Derived::log2_floor_nz_16(static_cast<uint16_t>(m)));
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_32)

    static inline uint32_t bit_floor_nz_32(uint32_t x) noexcept
    {
        return static_cast<uint32_t>(1u) << Derived::log2_floor_nz_32(x);
    }

    static inline uint32_t bit_ceil_nz_32(uint32_t x) noexcept
    {
        const uint32_t m = x - 1u;
        return m == 0u ? static_cast<uint32_t>(1) : (static_cast<uint32_t>(2u) << Derived::log2_floor_nz_32(m));
    }

#endif

// On 32-bit targets log2_floor_nz_64 is the hi/lo split over the 32-bit scan,
// which still beats a 64-bit smear, so either macro enables the override.
#if defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_64) || defined(VX_DETAIL_BIT_MSVC_LOG2_FLOOR_NZ_32)

    static inline uint64_t bit_floor_nz_64(uint64_t x) noexcept
    {
        return static_cast<uint64_t>(1u) << Derived::log2_floor_nz_64(x);
    }

    static inline uint64_t bit_ceil_nz_64(uint64_t x) noexcept
    {
        const uint64_t m = x - 1ull;
        return m == 0ull ? static_cast<uint64_t>(1) : (static_cast<uint64_t>(2u) << Derived::log2_floor_nz_64(m));
    }

#endif
};

template <typename Base, typename Derived>
struct bit_compiler_ops : bit_ops_msvc<Base, Derived>
{};

} // namespace detail
} // namespace bit
} // namespace vx
