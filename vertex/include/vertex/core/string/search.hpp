#pragma once

#include "vertex/base/type_traits.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/string/_common/str_common.hpp"
#include "vertex/base/string/cstring.hpp"
#include "vertex/core/string/string_compare.hpp"
#include "vertex/base/traits/is_character.hpp"
#include "vertex/core/traits/string_traits.hpp"

namespace vx {
namespace str {
namespace detail {

template <typename C>
constexpr bool contains_char(const C* v, const size_type vn, const C c) noexcept
{
    for (size_type i = 0; i < vn; ++i)
    {
        if (v[i] == c)
        {
            return true;
        }
    }
    return false;
}

template <typename C, typename Pred>
constexpr size_type scan_forward(const C* s, const size_type n, const size_type off, const Pred& pred) noexcept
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

template <typename C, typename Pred>
constexpr size_type scan_backward(const C* s, const size_type n, const size_type off, const Pred& pred) noexcept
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
template <typename C, bool Match>
struct in_set
{
    const C* v;
    size_type n;

    constexpr bool operator()(const C c) const noexcept
    {
        return contains_char(v, n, c) == Match;
    }
};

template <typename C, bool Match>
struct is_ch
{
    C value;

    constexpr bool operator()(const C c) const noexcept
    {
        return (c == value) == Match;
    }
};

} // namespace detail

//=========================================================================
// starts_with
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool starts_with(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    return b_size <= a_size && str::equal(a, b_size, b, b_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool starts_with(const C* a, const C* b) noexcept
{
    return starts_with(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr bool starts_with(const S1& a, const S2& b) noexcept
{
    return str::starts_with(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool starts_with(const S& a, const C* b) noexcept
{
    return str::starts_with(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool starts_with(const C* a, const S& b) noexcept
{
    return str::starts_with(a, length(a), b.data(), b.size());
}

//=========================================================================
// ends_with
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool ends_with(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    return b_size <= a_size && str::equal(a + (a_size - b_size), b_size, b, b_size);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool ends_with(const C* a, const C* b) noexcept
{
    return ends_with(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr bool ends_with(const S1& a, const S2& b) noexcept
{
    return str::ends_with(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool ends_with(const S& a, const C* b) noexcept
{
    return str::ends_with(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr bool ends_with(const C* a, const S& b) noexcept
{
    return str::ends_with(a, length(a), b.data(), b.size());
}

//=========================================================================
// find
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find(const C* s, const size_type size, const C c, const size_type off = 0) noexcept
{
    if (off >= size)
    {
        return npos;
    }

    const C* const p = str::find_n(s + off, size - off, c);
    return p ? static_cast<size_type>(p - s) : npos;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = 0) noexcept
{
    if (off > size || v_size > size - off)
    {
        return npos;
    }
    if (v_size == 0)
    {
        return off;
    }

    const size_type end = size - v_size + 1; // one past the last possible start

    for (size_type i = off; i < end; ++i)
    {
        if (s[i] != v[0])
        {
            // skip ahead to the next possible start
            i = str::find(s, end, v[0], i + 1);
            if (i == npos)
            {
                break;
            }
        }

        // check the last character before paying for the full comparison
        if (s[i + v_size - 1] == v[v_size - 1] && str::equal(s + i, v_size, v, v_size))
        {
            return i;
        }
    }
    return npos;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find(const C* s, const C* v, const size_type off = 0) noexcept
{
    return find(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find(const S1& s, const S2& v, const size_type off = 0) noexcept
{
    return str::find(s.data(), s.size(), v.data(), v.size(), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find(const S& s, const C* v, const size_type off = 0) noexcept
{
    return str::find(s.data(), s.size(), v, length(v), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find(const C* s, const S& v, const size_type off = 0) noexcept
{
    return str::find(s, length(s), v.data(), v.size(), off);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find(const C* s, const C c, const size_type off = 0) noexcept
{
    return find(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find(const S& s, const typename S::value_type c, const size_type off = 0) noexcept
{
    return str::find(s.data(), s.size(), c, off);
}

//=========================================================================
// rfind
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type rfind(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = npos) noexcept
{
    if (v_size > size)
    {
        return npos;
    }
    for (size_type i = (off < size - v_size ? off : size - v_size) + 1; i-- > 0;)
    {
        // check one character before paying for the full comparison
        if (v_size == 0 || (s[i] == v[0] && str::equal(s + i, v_size, v, v_size)))
        {
            return i;
        }
    }
    return npos;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type rfind(const C* s, const C* v, const size_type off = npos) noexcept
{
    return rfind(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type rfind(const S1& s, const S2& v, const size_type off = npos) noexcept
{
    return str::rfind(s.data(), s.size(), v.data(), v.size(), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type rfind(const S& s, const C* v, const size_type off = npos) noexcept
{
    return str::rfind(s.data(), s.size(), v, length(v), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type rfind(const C* s, const S& v, const size_type off = npos) noexcept
{
    return str::rfind(s, length(s), v.data(), v.size(), off);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type rfind(const C* s, const size_type size, const C c, const size_type off = npos) noexcept
{
    return detail::scan_backward(s, size, off, detail::is_ch<C, true>{ c });
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type rfind(const C* s, const C c, const size_type off = npos) noexcept
{
    return rfind(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type rfind(const S& s, const typename S::value_type c, const size_type off = npos) noexcept
{
    return str::rfind(s.data(), s.size(), c, off);
}

//=========================================================================
// count
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type count(const C* a, const size_type a_size, const C* b, const size_type b_size) noexcept
{
    // Non-overlapping matches. An empty value matches nothing.
    size_type total = 0;
    for (size_type i = 0; b_size != 0; i += b_size, ++total)
    {
        i = str::find(a, a_size, b, b_size, i);
        if (i == npos)
        {
            break;
        }
    }
    return total;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type count(const C* a, const C* b) noexcept
{
    return count(a, length(a), b, length(b));
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type count(const S1& a, const S2& b) noexcept
{
    return str::count(a.data(), a.size(), b.data(), b.size());
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type count(const S& a, const C* b) noexcept
{
    return str::count(a.data(), a.size(), b, length(b));
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type count(const C* a, const S& b) noexcept
{
    return str::count(a, length(a), b.data(), b.size());
}

//=========================================================================
// find_first_of
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_of(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = 0) noexcept
{
    return detail::scan_forward(s, size, off, detail::in_set<C, true>{ v, v_size });
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_of(const C* s, const C* v, const size_type off = 0) noexcept
{
    return find_first_of(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find_first_of(const S1& s, const S2& v, const size_type off = 0) noexcept
{
    return str::find_first_of(s.data(), s.size(), v.data(), v.size(), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_first_of(const S& s, const C* v, const size_type off = 0) noexcept
{
    return str::find_first_of(s.data(), s.size(), v, length(v), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_first_of(const C* s, const S& v, const size_type off = 0) noexcept
{
    return str::find_first_of(s, length(s), v.data(), v.size(), off);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_of(const C* s, const size_type size, const C c, const size_type off = 0) noexcept
{
    return str::find(s, size, c, off);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_of(const C* s, const C c, const size_type off = 0) noexcept
{
    return find_first_of(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find_first_of(const S& s, const typename S::value_type c, const size_type off = 0) noexcept
{
    return str::find(s.data(), s.size(), c, off);
}

//=========================================================================
// find_last_of
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_of(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = npos) noexcept
{
    return detail::scan_backward(s, size, off, detail::in_set<C, true>{ v, v_size });
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_of(const C* s, const C* v, const size_type off = npos) noexcept
{
    return find_last_of(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find_last_of(const S1& s, const S2& v, const size_type off = npos) noexcept
{
    return str::find_last_of(s.data(), s.size(), v.data(), v.size(), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_last_of(const S& s, const C* v, const size_type off = npos) noexcept
{
    return str::find_last_of(s.data(), s.size(), v, length(v), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_last_of(const C* s, const S& v, const size_type off = npos) noexcept
{
    return str::find_last_of(s, length(s), v.data(), v.size(), off);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_of(const C* s, const size_type size, const C c, const size_type off = npos) noexcept
{
    return str::rfind(s, size, c, off);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_of(const C* s, const C c, const size_type off = npos) noexcept
{
    return find_last_of(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find_last_of(const S& s, const typename S::value_type c, const size_type off = npos) noexcept
{
    return str::rfind(s.data(), s.size(), c, off);
}

//=========================================================================
// find_first_not_of
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_not_of(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = 0) noexcept
{
    return detail::scan_forward(s, size, off, detail::in_set<C, false>{ v, v_size });
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_not_of(const C* s, const C* v, const size_type off = 0) noexcept
{
    return find_first_not_of(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find_first_not_of(const S1& s, const S2& v, const size_type off = 0) noexcept
{
    return str::find_first_not_of(s.data(), s.size(), v.data(), v.size(), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_first_not_of(const S& s, const C* v, const size_type off = 0) noexcept
{
    return str::find_first_not_of(s.data(), s.size(), v, length(v), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_first_not_of(const C* s, const S& v, const size_type off = 0) noexcept
{
    return str::find_first_not_of(s, length(s), v.data(), v.size(), off);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_not_of(const C* s, const size_type size, const C c, const size_type off = 0) noexcept
{
    return detail::scan_forward(s, size, off, detail::is_ch<C, false>{ c });
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_first_not_of(const C* s, const C c, const size_type off = 0) noexcept
{
    return find_first_not_of(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find_first_not_of(const S& s, const typename S::value_type c, const size_type off = 0) noexcept
{
    return str::find_first_not_of(s.data(), s.size(), c, off);
}

//=========================================================================
// find_last_not_of
//=========================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_not_of(const C* s, const size_type size, const C* v, const size_type v_size, const size_type off = npos) noexcept
{
    return detail::scan_backward(s, size, off, detail::in_set<C, false>{ v, v_size });
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_not_of(const C* s, const C* v, const size_type off = npos) noexcept
{
    return find_last_not_of(s, length(s), v, length(v), off);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible<S1, S2>::value)>
constexpr size_type find_last_not_of(const S1& s, const S2& v, const size_type off = npos) noexcept
{
    return str::find_last_not_of(s.data(), s.size(), v.data(), v.size(), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_last_not_of(const S& s, const C* v, const size_type off = npos) noexcept
{
    return str::find_last_not_of(s.data(), s.size(), v, length(v), off);
}

template <typename S, typename C, VX_REQUIRES(traits::is_string_of<S, C>::value)>
constexpr size_type find_last_not_of(const C* s, const S& v, const size_type off = npos) noexcept
{
    return str::find_last_not_of(s, length(s), v.data(), v.size(), off);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_not_of(const C* s, const size_type size, const C c, const size_type off = npos) noexcept
{
    return detail::scan_backward(s, size, off, detail::is_ch<C, false>{ c });
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_type find_last_not_of(const C* s, const C c, const size_type off = npos) noexcept
{
    return find_last_not_of(s, length(s), c, off);
}

template <typename S, VX_REQUIRES(traits::is_string_like<S>::value)>
constexpr size_type find_last_not_of(const S& s, const typename S::value_type c, const size_type off = npos) noexcept
{
    return str::find_last_not_of(s.data(), s.size(), c, off);
}

} // namespace str
} // namespace vx
