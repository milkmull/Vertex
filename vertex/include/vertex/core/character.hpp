#pragma once

#include "vertex/core/requires.hpp"
#include "vertex/core/type_traits.hpp"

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

template <typename C, typename Pred>
constexpr bool all_of(const C* s, const size_t n, Pred pred)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (!pred(s[i]))
        {
            return false;
        }
    }
    return true;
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

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_upper(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_upper<C>);
}

//==============================================================================
// is_lower
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_lower(const C c) noexcept
{
    return ('a' <= c) && (c <= 'z');
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_lower(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_lower<C>);
}

//==============================================================================
// is_alpha
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_alpha(const C c) noexcept
{
    return is_upper(c) || is_lower(c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_alpha(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_alpha<C>);
}

//==============================================================================
// is_digit
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_digit(const C c) noexcept
{
    return ('0' <= c) && (c <= '9');
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_digit(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_digit<C>);
}

//==============================================================================
// is_alnum
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_alnum(const C c) noexcept
{
    return is_alpha(c) || is_digit(c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_alnum(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_alnum<C>);
}

//==============================================================================
// is_ascii
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_ascii(const C c) noexcept
{
    return detail::code(c) < 0x80ULL;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_ascii(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_ascii<C>);
}

//==============================================================================
// is_space
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_space(const C c) noexcept
{
    return (c == ' ') || (c == '\t') || (c == '\r') || (c == '\n') || (c == '\f') || (c == '\v');
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_space(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_space<C>);
}

//==============================================================================
// is_blank
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_blank(const C c) noexcept
{
    return (c == ' ') || (c == '\t');
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_blank(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_blank<C>);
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

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_ctrl(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_ctrl<C>);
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

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_print(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_print<C>);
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

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_graph(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_graph<C>);
}

//==============================================================================
// is_punct
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_punct(const C c) noexcept
{
    return is_graph(c) && !is_alnum(c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool all_is_punct(const C* s, const size_t n) noexcept
{
    return detail::all_of(s, n, is_punct<C>);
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

// Precondition: c is an ASCII letter. Other characters are altered by the bit
// operation (e.g. '@' becomes '`').
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr C to_lower_ascii_unchecked(const C c) noexcept
{
    return static_cast<C>(c | static_cast<C>(0x20));
}

//==============================================================================
// to_upper
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr C to_upper(const C c) noexcept
{
    return is_lower(c) ? static_cast<C>(c - ('a' - 'A')) : c;
}

// Precondition: c is an ASCII letter. Other characters are altered by the bit
// operation (e.g. '`' becomes '@', and ' ' becomes '\0').
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr C to_upper_ascii_unchecked(const C c) noexcept
{
    return static_cast<C>(c & static_cast<C>(~0x20));
}

//==============================================================================
// case_compare
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int case_compare(const C c1, const C c2) noexcept
{
    return compare(to_lower(c1), to_lower(c2));
}

// Precondition: both c1 and c2 are ASCII letters. Non-letters can compare
// equal incorrectly (e.g. '@' and '`').
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int case_compare_ascii_unchecked(const C c1, const C c2) noexcept
{
    return compare(to_lower_ascii_unchecked(c1), to_lower_ascii_unchecked(c2));
}

} // namespace str
} // namespace vx
