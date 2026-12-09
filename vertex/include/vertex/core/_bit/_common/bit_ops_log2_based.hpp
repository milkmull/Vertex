#pragma once

#include "vertex/config/types.hpp"
#include "vertex/core/_bit/_backends/generic/bit_ops.hpp"

namespace vx {
namespace bit {
namespace detail {

//=============================================================================
// bit_ops_log2_based
//=============================================================================

// Sits between bit_ops_generic and the compiler backends (msvc, gcc). It
// replaces the generic bit_floor / bit_ceil family, which smears bits with a
// chain of shift-or steps, with versions built on Derived::log2_floor (one
// bsr / clz plus a shift). log2_floor itself is not overridden here, so the
// generic definition (width - 1 - countl_zero_nz) or a backend override is
// picked up through Derived.
//
// bit_floor_nz and bit_floor must stay overridden together: generic's
// bit_floor_nz calls Derived::bit_floor.

template <typename Derived>
struct bit_ops_log2_based : bit_ops_generic<Derived>
{
    //=========================================================================
    // bit_floor_nz (x != 0)
    //=========================================================================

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

    //=========================================================================
    // bit_floor
    //=========================================================================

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

    //=========================================================================
    // bit_ceil_gt1 (x > 1)
    //=========================================================================

    // The highest set bit of x - 1 is at index k, so the answer is 2 << k.
    // For unsigned types the shift wraps to 0 when the result is not
    // representable, matching generic.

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

    //=========================================================================
    // bit_ceil
    //=========================================================================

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
};

} // namespace detail
} // namespace bit
} // namespace vx
