#pragma once

#include "vertex/core/algorithm/compare.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/str_common.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"
#include "vertex/core/traits/string_traits.hpp"

// Ranged comparisons. Nulls are ordinary characters and char is ordered as
// unsigned char.

namespace vx {
namespace str {
namespace detail {

// The value a character is ordered by.
template <typename C, size_type = sizeof(C)>
struct char_ordinal
{
    static constexpr C get(const C c) noexcept
    {
        return c;
    }
};

// 8-bit characters are ordered as unsigned.
template <typename C>
struct char_ordinal<C, 1>
{
    static constexpr unsigned char get(const C c) noexcept
    {
        return static_cast<unsigned char>(c);
    }
};

} // namespace detail

//=========================================================================
// compare
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int compare(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    const size_type n = a_size < b_size ? a_size : b_size;

#if VX_HAVE_IS_CONSTANT_EVALUATED

    // one byte types order as unsigned bytes, which is exactly a memory compare
    if constexpr (sizeof(C) == 1)
    {
        if (!traits::is_constant_evaluated())
        {
            const int r = mem::compare(a, b, n);
            if (r != 0)
            {
                return r < 0 ? -1 : 1;
            }

            return (a_size < b_size) ? -1 : (a_size > b_size);
        }
    }

#endif

    for (size_type i = 0; i < n; ++i)
    {
        if (a[i] != b[i])
        {
            return detail::char_ordinal<C>::get(a[i]) < detail::char_ordinal<C>::get(b[i]) ? -1 : 1;
        }
    }

    return (a_size < b_size) ? -1 : (a_size > b_size);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr int compare(const S1& a, const S2& b) noexcept
{
    return str::compare(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr int compare(const S& a, const C* b) noexcept
{
    return str::compare(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr int compare(const C* a, const S& b) noexcept
{
    return str::compare(a, length(a), b.data(), b.size());
}

//=========================================================================
// equal
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool equal(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    // not with compare: for this the order does not matter, and any type can use memcmp
    return a_size == b_size && range::equal(a, b, a_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool equal(const C* a, const C* b) noexcept
{
    return str::equal(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr bool equal(const S1& a, const S2& b) noexcept
{
    return str::equal(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool equal(const S& a, const C* b) noexcept
{
    return str::equal(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool equal(const C* a, const S& b) noexcept
{
    return str::equal(a, length(a), b.data(), b.size());
}

//=========================================================================
// case_compare
//=========================================================================
// ASCII case folding, then ordering as compare does.

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int case_compare(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    const size_type n = a_size < b_size ? a_size : b_size;
    for (size_type i = 0; i < n; ++i)
    {
        const C x = str::to_lower(a[i]);
        const C y = str::to_lower(b[i]);
        if (x != y)
        {
            return detail::char_ordinal<C>::get(x) < detail::char_ordinal<C>::get(y) ? -1 : 1;
        }
    }
    return a_size < b_size ? -1 : (a_size > b_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int case_compare(const C* a, const C* b) noexcept
{
    return str::case_compare(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr int case_compare(const S1& a, const S2& b) noexcept
{
    return str::case_compare(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr int case_compare(const S& a, const C* b) noexcept
{
    return str::case_compare(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr int case_compare(const C* a, const S& b) noexcept
{
    return str::case_compare(a, length(a), b.data(), b.size());
}

} // namespace str
} // namespace vx
