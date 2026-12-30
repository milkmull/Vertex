#pragma once

#include "vertex/core/error/assert.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace str {

namespace detail {

// Widens any character type to a common unsigned type without truncation.
// Negative values (e.g. signed char >= 0x80) become very large and therefore
// fall outside every ASCII range check.
template <typename C>
constexpr unsigned long long code(const C c) noexcept
{
    return static_cast<unsigned long long>(c);
}

} // namespace detail

//==============================================================================
// compare
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int compare(const C c1, const C c2) noexcept
{
    const unsigned long long a = detail::code(c1);
    const unsigned long long b = detail::code(c2);
    return (a < b) ? -1 : (a > b);
}

//==============================================================================
// is_upper
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_upper(const C c) noexcept
{
    return ('A' <= c) && (c <= 'Z');
}

//==============================================================================
// is_lower
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_lower(const C c) noexcept
{
    return ('a' <= c) && (c <= 'z');
}

//==============================================================================
// is_alpha
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_alpha(const C c) noexcept
{
    return is_upper(c) || is_lower(c);
}

//==============================================================================
// is_digit
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_digit(const C c) noexcept
{
    return ('0' <= c) && (c <= '9');
}

//==============================================================================
// is_alnum
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_alnum(const C c) noexcept
{
    return is_alpha(c) || is_digit(c);
}

//==============================================================================
// is_ascii
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_ascii(const C c) noexcept
{
    return detail::code(c) < 0x80ULL;
}

//==============================================================================
// is_space
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_space(const C c) noexcept
{
    return (c == ' ') || (c == '\t') || (c == '\r') || (c == '\n') || (c == '\f') || (c == '\v');
}

//==============================================================================
// is_blank
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_blank(const C c) noexcept
{
    return (c == ' ') || (c == '\t');
}

//==============================================================================
// is_ctrl
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_ctrl(const C c) noexcept
{
    const unsigned long long v = detail::code(c);
    return (v <= 0x1fULL) || (v == 0x7fULL);
}

//==============================================================================
// is_print
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_print(const C c) noexcept
{
    const unsigned long long v = detail::code(c);
    return (v >= 0x20ULL) && (v <= 0x7eULL);
}

//==============================================================================
// is_graph
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_graph(const C c) noexcept
{
    const unsigned long long v = detail::code(c);
    return (v >= 0x21ULL) && (v <= 0x7eULL);
}

//==============================================================================
// is_punct
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_punct(const C c) noexcept
{
    return is_graph(c) && !is_alnum(c);
}

//==============================================================================
// is_hex_digit / hex_value
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_hex_digit(const C c) noexcept
{
    return is_digit(c) || (('A' <= c) && (c <= 'F')) || (('a' <= c) && (c <= 'f'));
}

// Returns the value [0, 15] of a hex digit, or -1 if c is not a hex digit.
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int hex_value(const C c) noexcept
{
    if (is_digit(c))
    {
        return static_cast<int>(c - '0');
    }
    if (('A' <= c) && (c <= 'F'))
    {
        return static_cast<int>(c - 'A') + 10;
    }
    if (('a' <= c) && (c <= 'f'))
    {
        return static_cast<int>(c - 'a') + 10;
    }
    return -1;
}

//==============================================================================
// to_lower
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr C to_lower(const C c) noexcept
{
    return is_upper(c) ? static_cast<C>(c + ('a' - 'A')) : c;
}

namespace ascii {

// Precondition: c is an ASCII letter. Other characters are altered by the bit
// operation (e.g. '@' becomes '`'). Not asserted, so it is safe to use when
// only testing for a particular letter: (to_lower(c) == 'x') is true only for
// 'x' and 'X', whatever c is.
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr C to_lower(const C c) noexcept
{
    return static_cast<C>(c | static_cast<C>(0x20));
}

} // namespace ascii

//==============================================================================
// to_upper
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr C to_upper(const C c) noexcept
{
    return is_lower(c) ? static_cast<C>(c - ('a' - 'A')) : c;
}

namespace ascii {

// Precondition: c is an ASCII letter. Other characters are altered by the bit
// operation (e.g. '`' becomes '@', and ' ' becomes '\0').
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr C to_upper(const C c) noexcept
{
    return static_cast<C>(c & static_cast<C>(~0x20));
}

} // namespace ascii

//==============================================================================
// case_compare
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int case_compare(const C c1, const C c2) noexcept
{
    return compare(to_lower(c1), to_lower(c2));
}

namespace ascii {

// Precondition: both c1 and c2 are ASCII letters. Non-letters can compare
// equal incorrectly (e.g. '@' and '`').
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int case_compare(const C c1, const C c2) noexcept
{
    return compare(ascii::to_lower(c1), ascii::to_lower(c2));
}

} // namespace ascii

} // namespace str
} // namespace vx
