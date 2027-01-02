#pragma once

#include "vertex/config/endian.hpp"
#include "vertex/core/bit.hpp"

namespace vx {
namespace cpu {
namespace endian {

//=============================================================================
// order
//=============================================================================

enum class order
{
    big = VX_ENDIAN_ORDER_BIG,
    little = VX_ENDIAN_ORDER_LITTLE,
    native = VX_ENDIAN_ORDER_NATIVE
};

//=============================================================================
// conversion
//
// T is any type that bit::byteswap accepts. To convert a floating-point value, use
// bit::bit_cast to get an integer first: a swapped float may not be a valid float.
//=============================================================================

// Swaps the bytes of x if the two orders differ.
template <typename T>
constexpr T convert(T x, order from, order to) noexcept
{
    return (from == to) ? x : bit::byteswap(x);
}

template <typename T>
constexpr T big_to_native(T x) noexcept
{
    return convert(x, order::big, order::native);
}

template <typename T>
constexpr T native_to_big(T x) noexcept
{
    return convert(x, order::native, order::big);
}

template <typename T>
constexpr T little_to_native(T x) noexcept
{
    return convert(x, order::little, order::native);
}

template <typename T>
constexpr T native_to_little(T x) noexcept
{
    return convert(x, order::native, order::little);
}

} // namespace endian
} // namespace cpu
} // namespace vx
