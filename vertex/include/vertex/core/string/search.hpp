#pragma once

#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/str_bounds.hpp"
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

template <typename Tr, typename C = typename Tr::char_type>
constexpr bool starts_with(const C* s, const size_type n, const C* v, const size_type vn) noexcept
{
    return vn <= n && equal<Tr>(s, vn, v, vn);
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr bool ends_with(const C* s, const size_type n, const C* v, const size_type vn) noexcept
{
    return vn <= n && equal<Tr>(s + (n - vn), vn, v, vn);
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type find(const C* s, const size_type n, const size_type off, const C* v, const size_type vn) noexcept
{
    if (off > n || vn > n - off)
    {
        return npos;
    }
    for (size_type i = off; i <= n - vn; ++i)
    {
        if (equal<Tr>(s + i, vn, v, vn))
        {
            return i;
        }
    }
    return npos;
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type rfind(const C* s, const size_type n, const size_type off, const C* v, const size_type vn) noexcept
{
    if (vn > n)
    {
        return npos;
    }
    for (size_type i = (off < n - vn ? off : n - vn) + 1; i-- > 0;)
    {
        if (equal<Tr>(s + i, vn, v, vn))
        {
            return i;
        }
    }
    return npos;
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr bool contains_char(const C* v, const size_type vn, const C c) noexcept
{
    for (size_type i = 0; i < vn; ++i)
    {
        if (Tr::eq(v[i], c))
        {
            return true;
        }
    }
    return false;
}

template <typename Tr, typename Pred, typename C = typename Tr::char_type>
constexpr size_type scan_forward(const C* s, const size_type n, const size_type off, Pred pred) noexcept
{
    for (size_type i = off; i < n; ++i)
    {
        if (pred(s[i]))
        {
            return i;
        }
    }
    return npos;
}

template <typename Tr, typename Pred, typename C = typename Tr::char_type>
constexpr size_type scan_backward(const C* s, const size_type n, const size_type off, Pred pred) noexcept
{
    for (size_type i = n ? (off < n - 1 ? off : n - 1) + 1 : 0; i-- > 0;)
    {
        if (pred(s[i]))
        {
            return i;
        }
    }
    return npos;
}

// Functors rather than lambdas: these must work in C++17 constant evaluation.
template <typename Tr, bool Match>
struct in_set
{
    using C = typename Tr::char_type;
    const C* v;
    size_type n;
    constexpr bool operator()(const C c) const noexcept { return contains_char<Tr>(v, n, c) == Match; }
};

template <typename Tr, bool Match>
struct is_ch
{
    using C = typename Tr::char_type;
    C value;
    constexpr bool operator()(const C c) const noexcept { return Tr::eq(c, value) == Match; }
};

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type find_first_of(const C* s, const size_type n, const size_type off, const C* v, const size_type vn) noexcept
{
    return scan_forward<Tr>(s, n, off, in_set<Tr, true>{ v, vn });
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type find_last_of(const C* s, const size_type n, const size_type off, const C* v, const size_type vn) noexcept
{
    return scan_backward<Tr>(s, n, off, in_set<Tr, true>{ v, vn });
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type find_first_not_of(const C* s, const size_type n, const size_type off, const C* v, const size_type vn) noexcept
{
    return scan_forward<Tr>(s, n, off, in_set<Tr, false>{ v, vn });
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type find_last_not_of(const C* s, const size_type n, const size_type off, const C* v, const size_type vn) noexcept
{
    return scan_backward<Tr>(s, n, off, in_set<Tr, false>{ v, vn });
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type find_ch(const C* s, const size_type n, const size_type off, const C c) noexcept
{
    return scan_forward<Tr>(s, n, off, is_ch<Tr, true>{ c });
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type rfind_ch(const C* s, const size_type n, const size_type off, const C c) noexcept
{
    return scan_backward<Tr>(s, n, off, is_ch<Tr, true>{ c });
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type find_not_ch(const C* s, const size_type n, const size_type off, const C c) noexcept
{
    return scan_forward<Tr>(s, n, off, is_ch<Tr, false>{ c });
}

template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type rfind_not_ch(const C* s, const size_type n, const size_type off, const C c) noexcept
{
    return scan_backward<Tr>(s, n, off, is_ch<Tr, false>{ c });
}

// Non-overlapping matches. An empty value matches nothing.
template <typename Tr, typename C = typename Tr::char_type>
constexpr size_type count(const C* s, const size_type n, const C* v, const size_type vn) noexcept
{
    size_type total = 0;
    for (size_type i = 0; vn != 0; i += vn, ++total)
    {
        i = find<Tr>(s, n, i, v, vn);
        if (i == npos)
        {
            break;
        }
    }
    return total;
}

} // namespace detail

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

//=========================================================================
// starts_with
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool starts_with(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    return detail::starts_with<char_traits<C>>(a, a_size, b, b_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool starts_with(const C* a, const C* b) noexcept
{
    return starts_with(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr bool starts_with(const S1& a, const S2& b) noexcept
{
    return detail::starts_with<typename S1::traits_type>(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool starts_with(const S& a, const C* b) noexcept
{
    return detail::starts_with<typename S::traits_type>(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool starts_with(const C* a, const S& b) noexcept
{
    return detail::starts_with<typename S::traits_type>(a, length(a), b.data(), b.size());
}

//=========================================================================
// ends_with
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool ends_with(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    return detail::ends_with<char_traits<C>>(a, a_size, b, b_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool ends_with(const C* a, const C* b) noexcept
{
    return ends_with(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr bool ends_with(const S1& a, const S2& b) noexcept
{
    return detail::ends_with<typename S1::traits_type>(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool ends_with(const S& a, const C* b) noexcept
{
    return detail::ends_with<typename S::traits_type>(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool ends_with(const C* a, const S& b) noexcept
{
    return detail::ends_with<typename S::traits_type>(a, length(a), b.data(), b.size());
}

//=========================================================================
// count
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type count(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    return detail::count<char_traits<C>>(a, a_size, b, b_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type count(const C* a, const C* b) noexcept
{
    return count(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type count(const S1& a, const S2& b) noexcept
{
    return detail::count<typename S1::traits_type>(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type count(const S& a, const C* b) noexcept
{
    return detail::count<typename S::traits_type>(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type count(const C* a, const S& b) noexcept
{
    return detail::count<typename S::traits_type>(a, length(a), b.data(), b.size());
}

//=========================================================================
// find
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = 0) noexcept
{
    return detail::find<char_traits<C>>(s, size, off, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find(const C* s, const C* v, const size_type off = 0) noexcept
{
    return find(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find(const S1& s, const S2& v, const size_type off = 0) noexcept
{
    return detail::find<typename S1::traits_type>(s.data(), s.size(), off, v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find(const S& s, const C* v, const size_type off = 0) noexcept
{
    return detail::find<typename S::traits_type>(s.data(), s.size(), off, v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find(const C* s, const S& v, const size_type off = 0) noexcept
{
    return detail::find<typename S::traits_type>(s, length(s), off, v.data(), v.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find(const C* s, const size_type size, const C c, const size_type off = 0) noexcept
{
    return detail::find_ch<char_traits<C>>(s, size, off, c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find(const C* s, const C c, const size_type off = 0) noexcept
{
    return find(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find(const S& s, const typename S::value_type c, const size_type off = 0) noexcept
{
    return detail::find_ch<typename S::traits_type>(s.data(), s.size(), off, c);
}

//=========================================================================
// rfind
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type rfind(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = npos) noexcept
{
    return detail::rfind<char_traits<C>>(s, size, off, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type rfind(const C* s, const C* v, const size_type off = npos) noexcept
{
    return rfind(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type rfind(const S1& s, const S2& v, const size_type off = npos) noexcept
{
    return detail::rfind<typename S1::traits_type>(s.data(), s.size(), off, v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type rfind(const S& s, const C* v, const size_type off = npos) noexcept
{
    return detail::rfind<typename S::traits_type>(s.data(), s.size(), off, v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type rfind(const C* s, const S& v, const size_type off = npos) noexcept
{
    return detail::rfind<typename S::traits_type>(s, length(s), off, v.data(), v.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type rfind(const C* s, const size_type size, const C c, const size_type off = npos) noexcept
{
    return detail::rfind_ch<char_traits<C>>(s, size, off, c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type rfind(const C* s, const C c, const size_type off = npos) noexcept
{
    return rfind(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type rfind(const S& s, const typename S::value_type c, const size_type off = npos) noexcept
{
    return detail::rfind_ch<typename S::traits_type>(s.data(), s.size(), off, c);
}

//=========================================================================
// find_first_of
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_of(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = 0) noexcept
{
    return detail::find_first_of<char_traits<C>>(s, size, off, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_of(const C* s, const C* v, const size_type off = 0) noexcept
{
    return find_first_of(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find_first_of(const S1& s, const S2& v, const size_type off = 0) noexcept
{
    return detail::find_first_of<typename S1::traits_type>(s.data(), s.size(), off, v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_first_of(const S& s, const C* v, const size_type off = 0) noexcept
{
    return detail::find_first_of<typename S::traits_type>(s.data(), s.size(), off, v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_first_of(const C* s, const S& v, const size_type off = 0) noexcept
{
    return detail::find_first_of<typename S::traits_type>(s, length(s), off, v.data(), v.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_of(const C* s, const size_type size, const C c, const size_type off = 0) noexcept
{
    return detail::find_ch<char_traits<C>>(s, size, off, c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_of(const C* s, const C c, const size_type off = 0) noexcept
{
    return find_first_of(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find_first_of(const S& s, const typename S::value_type c, const size_type off = 0) noexcept
{
    return detail::find_ch<typename S::traits_type>(s.data(), s.size(), off, c);
}

//=========================================================================
// find_last_of
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_of(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = npos) noexcept
{
    return detail::find_last_of<char_traits<C>>(s, size, off, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_of(const C* s, const C* v, const size_type off = npos) noexcept
{
    return find_last_of(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find_last_of(const S1& s, const S2& v, const size_type off = npos) noexcept
{
    return detail::find_last_of<typename S1::traits_type>(s.data(), s.size(), off, v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_last_of(const S& s, const C* v, const size_type off = npos) noexcept
{
    return detail::find_last_of<typename S::traits_type>(s.data(), s.size(), off, v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_last_of(const C* s, const S& v, const size_type off = npos) noexcept
{
    return detail::find_last_of<typename S::traits_type>(s, length(s), off, v.data(), v.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_of(const C* s, const size_type size, const C c, const size_type off = npos) noexcept
{
    return detail::rfind_ch<char_traits<C>>(s, size, off, c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_of(const C* s, const C c, const size_type off = npos) noexcept
{
    return find_last_of(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find_last_of(const S& s, const typename S::value_type c, const size_type off = npos) noexcept
{
    return detail::rfind_ch<typename S::traits_type>(s.data(), s.size(), off, c);
}

//=========================================================================
// find_first_not_of
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_not_of(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = 0) noexcept
{
    return detail::find_first_not_of<char_traits<C>>(s, size, off, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_not_of(const C* s, const C* v, const size_type off = 0) noexcept
{
    return find_first_not_of(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find_first_not_of(const S1& s, const S2& v, const size_type off = 0) noexcept
{
    return detail::find_first_not_of<typename S1::traits_type>(s.data(), s.size(), off, v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_first_not_of(const S& s, const C* v, const size_type off = 0) noexcept
{
    return detail::find_first_not_of<typename S::traits_type>(s.data(), s.size(), off, v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_first_not_of(const C* s, const S& v, const size_type off = 0) noexcept
{
    return detail::find_first_not_of<typename S::traits_type>(s, length(s), off, v.data(), v.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_not_of(const C* s, const size_type size, const C c, const size_type off = 0) noexcept
{
    return detail::find_not_ch<char_traits<C>>(s, size, off, c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_not_of(const C* s, const C c, const size_type off = 0) noexcept
{
    return find_first_not_of(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find_first_not_of(const S& s, const typename S::value_type c, const size_type off = 0) noexcept
{
    return detail::find_not_ch<typename S::traits_type>(s.data(), s.size(), off, c);
}

//=========================================================================
// find_last_not_of
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_not_of(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = npos) noexcept
{
    return detail::find_last_not_of<char_traits<C>>(s, size, off, v, v_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_not_of(const C* s, const C* v, const size_type off = npos) noexcept
{
    return find_last_not_of(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find_last_not_of(const S1& s, const S2& v, const size_type off = npos) noexcept
{
    return detail::find_last_not_of<typename S1::traits_type>(s.data(), s.size(), off, v.data(), v.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_last_not_of(const S& s, const C* v, const size_type off = npos) noexcept
{
    return detail::find_last_not_of<typename S::traits_type>(s.data(), s.size(), off, v, length(v));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_last_not_of(const C* s, const S& v, const size_type off = npos) noexcept
{
    return detail::find_last_not_of<typename S::traits_type>(s, length(s), off, v.data(), v.size());
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_not_of(const C* s, const size_type size, const C c, const size_type off = npos) noexcept
{
    return detail::rfind_not_ch<char_traits<C>>(s, size, off, c);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_not_of(const C* s, const C c, const size_type off = npos) noexcept
{
    return find_last_not_of(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find_last_not_of(const S& s, const typename S::value_type c, const size_type off = npos) noexcept
{
    return detail::rfind_not_ch<typename S::traits_type>(s.data(), s.size(), off, c);
}

} // namespace str
} // namespace vx
