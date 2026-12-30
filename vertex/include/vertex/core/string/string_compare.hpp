#pragma once

#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/string_common.hpp"
#include "vertex/core/string/char_traits.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/string_traits.hpp"

namespace vx {
namespace str {
namespace detail {

template <typename Tr, typename C = typename Tr::char_type>
constexpr int compare(const C* a, const size_type an, const C* b, const size_type bn) noexcept
{
    const size_type n = an < bn ? an : bn;
    const int r = n ? Tr::compare(a, b, n) : 0;
    return r != 0 ? (r < 0 ? -1 : 1) : (an < bn ? -1 : (an > bn));
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr bool equal(const C* a, const size_type an, const C* b, const size_type bn) noexcept
{
    return an == bn && compare<Tr>(a, an, b, bn) == 0;
}

// ASCII case folding, then ordering by the traits.
template <typename Tr, typename C = typename Tr::char_type>
constexpr int case_compare(const C* a, const size_type an, const C* b, const size_type bn) noexcept
{
    const size_type n = an < bn ? an : bn;
    for (size_type i = 0; i < n; ++i)
    {
        const C x = str::to_lower(a[i]);
        const C y = str::to_lower(b[i]);
        if (!Tr::eq(x, y))
        {
            return Tr::lt(x, y) ? -1 : 1;
        }
    }
    return an < bn ? -1 : (an > bn);
}

} // namespace detail

//=========================================================================
// compare
//=========================================================================

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr int compare(const S1& a, const S2& b) noexcept
{
    return detail::compare<typename S1::traits_type>(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr int compare(const S& a, const C* b) noexcept
{
    return detail::compare<typename S::traits_type>(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr int compare(const C* a, const S& b) noexcept
{
    return detail::compare<typename S::traits_type>(a, length(a), b.data(), b.size());
}

//=========================================================================
// equal
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool equal(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    return detail::equal<char_traits<C>>(a, a_size, b, b_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool equal(const C* a, const C* b) noexcept
{
    return equal(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr bool equal(const S1& a, const S2& b) noexcept
{
    return detail::equal<typename S1::traits_type>(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool equal(const S& a, const C* b) noexcept
{
    return detail::equal<typename S::traits_type>(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool equal(const C* a, const S& b) noexcept
{
    return detail::equal<typename S::traits_type>(a, length(a), b.data(), b.size());
}

//=========================================================================
// case_compare
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int case_compare(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    return detail::case_compare<char_traits<C>>(a, a_size, b, b_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int case_compare(const C* a, const C* b) noexcept
{
    return case_compare(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr int case_compare(const S1& a, const S2& b) noexcept
{
    return detail::case_compare<typename S1::traits_type>(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr int case_compare(const S& a, const C* b) noexcept
{
    return detail::case_compare<typename S::traits_type>(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr int case_compare(const C* a, const S& b) noexcept
{
    return detail::case_compare<typename S::traits_type>(a, length(a), b.data(), b.size());
}

} // namespace str
} // namespace vx
