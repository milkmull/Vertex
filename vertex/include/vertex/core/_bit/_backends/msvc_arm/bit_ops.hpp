#pragma once

#include <intrin.h>

#include "vertex/config/types.hpp"
#include "vertex/core/_bit/_backends/msvc/bit_ops.hpp"
#include "vertex/core/_bit/_backends/msvc_arm/caps.hpp"

namespace vx {
namespace bit {
namespace detail {

//=============================================================================
// MSVC ARM / ARM64 / ARM64EC layer
//=============================================================================
//
// Overrides only what the msvc layer does not already do as well:
//   countl_zero (32/64) _CountLeadingZeros: zero-safe, one CLZ, no xor
//   popcount            _CountOneBits (ARM64 only)
//   countr_zero_64      _BitScanForward64 (ARM64)
//   log2_floor_64       _BitScanReverse64 (ARM64)
//
// countr_zero is deliberately not built from CLZ. _BitScanForward already
// lowers to RBIT + CLZ, which is shorter than the ~x & (x - 1) identity, so
// the msvc layer's scan-based forms are inherited for 8/16/32-bit. The same
// goes for log2_floor_8/16/32, where _BitScanReverse is CLZ-based and the
// index comes out directly.
//
// The 8/16-bit forms are widened by the msvc layer through Derived, and on
// ARM32 the 64-bit forms are split into 32-bit halves there, so both use the
// CLZ forms selected here.

template <typename Derived>
struct bit_ops_msvc_arm : bit_ops_msvc<Derived>
{
    using base = bit_ops_msvc<Derived>;

    //=========================================================================
    // countl_zero_nz / countl_zero
    //=========================================================================

    // CLZ is zero-safe (returns the width for 0), so one instruction serves
    // both forms.

#if defined(VX_DETAIL_BIT_MSVC_ARM_HAVE_CLZ)

    static VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEXPR int countl_zero_nz_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEVAL(return base::countl_zero_nz_32(x);)
        return static_cast<int>(_CountLeadingZeros(static_cast<unsigned long>(x)));
    }

    static VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEXPR int countl_zero_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEVAL(return base::countl_zero_32(x);)
        return static_cast<int>(_CountLeadingZeros(static_cast<unsigned long>(x)));
    }

#endif

#if defined(VX_DETAIL_BIT_MSVC_ARM_HAVE_CLZ64)

    static VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEXPR int countl_zero_nz_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEVAL(return base::countl_zero_nz_64(x);)
        return static_cast<int>(_CountLeadingZeros64(static_cast<unsigned __int64>(x)));
    }

    static VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEXPR int countl_zero_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_CLZ_CONSTEVAL(return base::countl_zero_64(x);)
        return static_cast<int>(_CountLeadingZeros64(static_cast<unsigned __int64>(x)));
    }

#endif

    //=========================================================================
    // 64-bit scans (ARM64)
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_ARM_HAVE_SCAN64)

    static VX_DETAIL_BIT_MSVC_ARM_SCAN64_CONSTEXPR int countr_zero_nz_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_SCAN64_CONSTEVAL(return base::countr_zero_nz_64(x);)
        unsigned long idx = 0;
        _BitScanForward64(&idx, x);
        return static_cast<int>(idx);
    }

    static VX_DETAIL_BIT_MSVC_ARM_SCAN64_CONSTEXPR int countr_zero_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_SCAN64_CONSTEVAL(return base::countr_zero_64(x);)
        unsigned long idx = 0;
        return _BitScanForward64(&idx, x) ? static_cast<int>(idx) : 64;
    }

    static VX_DETAIL_BIT_MSVC_ARM_SCAN64_CONSTEXPR int log2_floor_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_SCAN64_CONSTEVAL(return base::log2_floor_64(x);)
        unsigned long idx = 0;
        _BitScanReverse64(&idx, x);
        return static_cast<int>(idx);
    }

#endif

    //=========================================================================
    // popcount (ARM64 only; ARM32 keeps the generic SWAR version)
    //=========================================================================

#if defined(VX_DETAIL_BIT_MSVC_ARM_HAVE_POPCNT)

    // There is no 8/16-bit form; the zero-extended value is counted as 32-bit.
    static VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEXPR int popcount_8(uint8_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEVAL(return base::popcount_8(x);)
        return static_cast<int>(_CountOneBits(static_cast<unsigned long>(x)));
    }

    static VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEXPR int popcount_16(uint16_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEVAL(return base::popcount_16(x);)
        return static_cast<int>(_CountOneBits(static_cast<unsigned long>(x)));
    }

    static VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEXPR int popcount_32(uint32_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEVAL(return base::popcount_32(x);)
        return static_cast<int>(_CountOneBits(static_cast<unsigned long>(x)));
    }

    static VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEXPR int popcount_64(uint64_t x) noexcept
    {
        VX_DETAIL_BIT_MSVC_ARM_POPCNT_CONSTEVAL(return base::popcount_64(x);)
        return static_cast<int>(_CountOneBits64(static_cast<unsigned __int64>(x)));
    }

#endif
};

} // namespace detail
} // namespace bit
} // namespace vx
