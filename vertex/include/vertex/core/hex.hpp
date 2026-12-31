#pragma once

#include "vertex/core/error/assert.hpp"
#include "vertex/core/limits.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace hex {

inline constexpr unsigned char digits[] = "0123456789abcdef";

constexpr int invalid_value = INT_MAX;

// Lowercase hex digit for a value in [0, 15].
template <typename C = char, VX_REQUIRES(traits::is_char<C>::value)>
constexpr C digit(const size_t value) noexcept
{
    VX_ASSERT(value < 16);
    return static_cast<C>(digits[value & 0x0F]);
}

// Numeric value of a hex digit (either case), or invalid_value.
template <typename C = char, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int value(C c) noexcept
{
    if (c >= static_cast<C>('0') && c <= static_cast<C>('9'))
    {
        return static_cast<int>(c - static_cast<C>('0'));
    }

    c = static_cast<C>(c | 0x20); // fold to lowercase
    if (c >= static_cast<C>('a') && c <= static_cast<C>('f'))
    {
        return static_cast<int>(c - static_cast<C>('a')) + 10;
    }

    return invalid_value;
}

// Same as value(), but the caller must guarantee that c is a hex digit.
template <typename C = char, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int value_unchecked(const C c) noexcept
{
    VX_ASSERT(value(c) != invalid_value);
    return static_cast<int>(c & 0x0F) + (c > static_cast<C>('9') ? 9 : 0);
}

template <typename C = char, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_hex(const C c) noexcept
{
    return value(c) != invalid_value;
}

} // namespace hex
} // namespace vx
