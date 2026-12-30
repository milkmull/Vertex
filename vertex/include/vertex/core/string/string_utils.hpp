#pragma once

#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/string_access.hpp"
#include "vertex/core/string/_common/string_common.hpp"
#include "vertex/core/string/char_traits.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/string/search.hpp"
#include "vertex/core/string/string_view.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/string_traits.hpp"

// Character predicates over whole strings, ASCII case conversion and trimming.
// Predicates return false for empty input. Views returned by the trimming
// functions point into the source.

namespace vx {
namespace str {

//=========================================================================
// is_alpha
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_alpha(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_alpha(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_alpha(const C* s) noexcept
{
    return is_alpha(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_alpha(const S& s) noexcept
{
    return is_alpha(s.data(), s.size());
}

//=========================================================================
// is_numeric
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_numeric(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_digit(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_numeric(const C* s) noexcept
{
    return is_numeric(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_numeric(const S& s) noexcept
{
    return is_numeric(s.data(), s.size());
}

//=========================================================================
// is_alnum
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_alnum(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_alnum(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_alnum(const C* s) noexcept
{
    return is_alnum(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_alnum(const S& s) noexcept
{
    return is_alnum(s.data(), s.size());
}

//=========================================================================
// is_ascii
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_ascii(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_ascii(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_ascii(const C* s) noexcept
{
    return is_ascii(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_ascii(const S& s) noexcept
{
    return is_ascii(s.data(), s.size());
}

//=========================================================================
// is_space
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_space(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_space(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_space(const C* s) noexcept
{
    return is_space(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_space(const S& s) noexcept
{
    return is_space(s.data(), s.size());
}

//=========================================================================
// is_blank
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_blank(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_blank(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_blank(const C* s) noexcept
{
    return is_blank(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_blank(const S& s) noexcept
{
    return is_blank(s.data(), s.size());
}

//=========================================================================
// is_ctrl
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_ctrl(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_ctrl(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_ctrl(const C* s) noexcept
{
    return is_ctrl(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_ctrl(const S& s) noexcept
{
    return is_ctrl(s.data(), s.size());
}

//=========================================================================
// is_print
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_print(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_print(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_print(const C* s) noexcept
{
    return is_print(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_print(const S& s) noexcept
{
    return is_print(s.data(), s.size());
}

//=========================================================================
// is_graph
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_graph(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_graph(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_graph(const C* s) noexcept
{
    return is_graph(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_graph(const S& s) noexcept
{
    return is_graph(s.data(), s.size());
}

//=========================================================================
// is_punct
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_punct(const C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        if (!is_punct(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_punct(const C* s) noexcept
{
    return is_punct(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_punct(const S& s) noexcept
{
    return is_punct(s.data(), s.size());
}

//=========================================================================
// is_hex
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_hex(const C* s, const size_type size, const bool allow_prefix) noexcept
{
    size_type i = (allow_prefix && size > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) ? 2 : 0;
    for (; i < size; ++i)
    {
        if (!is_hex_digit(s[i]))
        {
            return false;
        }
    }
    return size != 0;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_hex(const C* s, const bool allow_prefix) noexcept
{
    return is_hex(s, length(s), allow_prefix);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr bool is_hex(const S& s, const bool allow_prefix) noexcept
{
    return is_hex(s.data(), s.size(), allow_prefix);
}

//=========================================================================
// to_lower
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr void to_lower(C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        s[i] = to_lower(s[i]);
    }
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr void to_lower(C* s) noexcept
{
    to_lower(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_mutable_string_like<S>::value)>
void to_lower(S& s) noexcept
{
    to_lower(mutable_data(s), s.size());
}

//=========================================================================
// to_upper
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr void to_upper(C* s, const size_type size) noexcept
{
    for (size_type i = 0; i < size; ++i)
    {
        s[i] = to_upper(s[i]);
    }
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr void to_upper(C* s) noexcept
{
    to_upper(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_mutable_string_like<S>::value)>
void to_upper(S& s) noexcept
{
    to_upper(mutable_data(s), s.size());
}

//=========================================================================
// to_title
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr void to_title(C* s, const size_type size) noexcept
{
    bool new_word = true;
    for (size_type i = 0; i < size; ++i)
    {
        const bool alpha = is_alpha(s[i]);
        if (alpha)
        {
            s[i] = new_word ? to_upper(s[i]) : to_lower(s[i]);
        }
        new_word = !alpha;
    }
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr void to_title(C* s) noexcept
{
    to_title(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_mutable_string_like<S>::value)>
void to_title(S& s) noexcept
{
    to_title(mutable_data(s), s.size());
}

//=========================================================================
// trimming helpers
//=========================================================================

namespace detail {

template <typename Tr, bool Left, bool Right, typename C = typename Tr::char_type>
constexpr basic_string_view<C, Tr> strip_space(const C* s, const size_type size) noexcept
{
    size_type start = 0;
    size_type end = size;
    while (Left && start < end && str::is_space(s[start]))
    {
        ++start;
    }
    while (Right && end > start && str::is_space(s[end - 1]))
    {
        --end;
    }
    return { s + start, end - start };
}

template <typename Tr, bool Left, bool Right, typename C = typename Tr::char_type>
constexpr basic_string_view<C, Tr> strip_set(const C* s, const size_type size, const C* v, const size_type vn) noexcept
{
    size_type start = 0;
    size_type end = size;
    while (Left && start < end && contains_char<Tr>(v, vn, s[start]))
    {
        ++start;
    }
    while (Right && end > start && contains_char<Tr>(v, vn, s[end - 1]))
    {
        --end;
    }
    return { s + start, end - start };
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr basic_string_view<C, Tr> trim_prefix(const C* s, const size_type n, const C* v, const size_type vn) noexcept
{
    return starts_with<Tr>(s, n, v, vn) ? basic_string_view<C, Tr>(s + vn, n - vn) : basic_string_view<C, Tr>(s, n);
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr basic_string_view<C, Tr> trim_suffix(const C* s, const size_type n, const C* v, const size_type vn) noexcept
{
    return basic_string_view<C, Tr>(s, ends_with<Tr>(s, n, v, vn) ? n - vn : n);
}

} // namespace detail

//=========================================================================
// strip
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> strip(const C* s, const size_type size) noexcept
{
    return detail::strip_space<char_traits<C>, true, true>(s, size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> strip(const C* s) noexcept
{
    return strip(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr basic_string_view<typename S::value_type, typename S::traits_type> strip(const S& s) noexcept
{
    return detail::strip_space<typename S::traits_type, true, true>(s.data(), s.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> strip(const C* s, const size_type size, const C* v, const size_type v_size) noexcept
{
    return detail::strip_set<char_traits<C>, true, true>(s, size, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> strip(const C* s, const C* v) noexcept
{
    return strip(s, length(s), v, length(v));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr basic_string_view<typename S1::value_type, typename S1::traits_type> strip(const S1& s, const S2& v) noexcept
{
    return detail::strip_set<typename S1::traits_type, true, true>(s.data(), s.size(), v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> strip(const S& s, const C* v) noexcept
{
    return detail::strip_set<typename S::traits_type, true, true>(s.data(), s.size(), v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> strip(const C* s, const S& v) noexcept
{
    return detail::strip_set<typename S::traits_type, true, true>(s, length(s), v.data(), v.size());
}

//=========================================================================
// lstrip
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> lstrip(const C* s, const size_type size) noexcept
{
    return detail::strip_space<char_traits<C>, true, false>(s, size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> lstrip(const C* s) noexcept
{
    return lstrip(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr basic_string_view<typename S::value_type, typename S::traits_type> lstrip(const S& s) noexcept
{
    return detail::strip_space<typename S::traits_type, true, false>(s.data(), s.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> lstrip(const C* s, const size_type size, const C* v, const size_type v_size) noexcept
{
    return detail::strip_set<char_traits<C>, true, false>(s, size, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> lstrip(const C* s, const C* v) noexcept
{
    return lstrip(s, length(s), v, length(v));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr basic_string_view<typename S1::value_type, typename S1::traits_type> lstrip(const S1& s, const S2& v) noexcept
{
    return detail::strip_set<typename S1::traits_type, true, false>(s.data(), s.size(), v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> lstrip(const S& s, const C* v) noexcept
{
    return detail::strip_set<typename S::traits_type, true, false>(s.data(), s.size(), v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> lstrip(const C* s, const S& v) noexcept
{
    return detail::strip_set<typename S::traits_type, true, false>(s, length(s), v.data(), v.size());
}

//=========================================================================
// rstrip
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> rstrip(const C* s, const size_type size) noexcept
{
    return detail::strip_space<char_traits<C>, false, true>(s, size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> rstrip(const C* s) noexcept
{
    return rstrip(s, length(s));
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr basic_string_view<typename S::value_type, typename S::traits_type> rstrip(const S& s) noexcept
{
    return detail::strip_space<typename S::traits_type, false, true>(s.data(), s.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> rstrip(const C* s, const size_type size, const C* v, const size_type v_size) noexcept
{
    return detail::strip_set<char_traits<C>, false, true>(s, size, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> rstrip(const C* s, const C* v) noexcept
{
    return rstrip(s, length(s), v, length(v));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr basic_string_view<typename S1::value_type, typename S1::traits_type> rstrip(const S1& s, const S2& v) noexcept
{
    return detail::strip_set<typename S1::traits_type, false, true>(s.data(), s.size(), v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> rstrip(const S& s, const C* v) noexcept
{
    return detail::strip_set<typename S::traits_type, false, true>(s.data(), s.size(), v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> rstrip(const C* s, const S& v) noexcept
{
    return detail::strip_set<typename S::traits_type, false, true>(s, length(s), v.data(), v.size());
}

//=========================================================================
// trim_prefix
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> trim_prefix(const C* s, const size_type size, const C* v, const size_type v_size) noexcept
{
    return detail::trim_prefix<char_traits<C>>(s, size, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> trim_prefix(const C* s, const C* v) noexcept
{
    return trim_prefix(s, length(s), v, length(v));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr basic_string_view<typename S1::value_type, typename S1::traits_type> trim_prefix(const S1& s, const S2& v) noexcept
{
    return detail::trim_prefix<typename S1::traits_type>(s.data(), s.size(), v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> trim_prefix(const S& s, const C* v) noexcept
{
    return detail::trim_prefix<typename S::traits_type>(s.data(), s.size(), v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> trim_prefix(const C* s, const S& v) noexcept
{
    return detail::trim_prefix<typename S::traits_type>(s, length(s), v.data(), v.size());
}

//=========================================================================
// trim_suffix
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> trim_suffix(const C* s, const size_type size, const C* v, const size_type v_size) noexcept
{
    return detail::trim_suffix<char_traits<C>>(s, size, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr basic_string_view<C> trim_suffix(const C* s, const C* v) noexcept
{
    return trim_suffix(s, length(s), v, length(v));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr basic_string_view<typename S1::value_type, typename S1::traits_type> trim_suffix(const S1& s, const S2& v) noexcept
{
    return detail::trim_suffix<typename S1::traits_type>(s.data(), s.size(), v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> trim_suffix(const S& s, const C* v) noexcept
{
    return detail::trim_suffix<typename S::traits_type>(s.data(), s.size(), v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr basic_string_view<C, typename S::traits_type> trim_suffix(const C* s, const S& v) noexcept
{
    return detail::trim_suffix<typename S::traits_type>(s, length(s), v.data(), v.size());
}

} // namespace str
} // namespace vx
