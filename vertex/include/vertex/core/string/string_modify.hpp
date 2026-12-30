#pragma once

#include "vertex/core/algorithm/remove.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/string_access.hpp"
#include "vertex/core/string/_common/string_common.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/string/string_utils.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_convertible.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/utility.hpp"

// Functions that write a new or resized string. All return err::none on
// success. Output strings must not overlap the inputs.
//
// Arguments marked "text" may be a null-terminated pointer or a string-like type
// with the same character type and traits as the destination.

namespace vx {
namespace str {
namespace detail {

// Is S usable as a text argument for the destination O? False, rather than an
// error, when O is not a string.
template <typename O, typename S, typename = void>
struct is_text : traits::false_type
{};

// clang-format off
template <typename O, typename S>
struct is_text<O, S, traits::void_t<typename O::value_type>>
    : traits::bool_constant<
        traits::is_mutable_string_like<O>::value &&
        !traits::is_same<S, decltype(nullptr)>::value &&
        (traits::is_convertible<const S&, const typename O::value_type*>::value ||
         traits::is_string_compatible<O, S>::value)>
{};
// clang-format on

// Is C exactly the character type of O? Prevents silent conversions.
template <typename O, typename C, typename = void>
struct is_char_of : traits::false_type
{};

// clang-format off
template <typename O, typename C>
struct is_char_of<O, C, traits::void_t<typename O::value_type>>
    : traits::bool_constant<
        traits::is_mutable_string_like<O>::value &&
        traits::is_same<C, typename O::value_type>::value>
{};
// clang-format on

template <typename C>
struct text
{
    const C* data;
    size_type size;
};

template <typename O, typename S, VX_REQUIRES(traits::is_string_compatible<O, S>::value)>
text<typename O::value_type> as_text(const S& s) noexcept
{
    return { s.data(), s.size() };
}

template <typename O>
text<typename O::value_type> as_text(const typename O::value_type* s) noexcept
{
    return { s, length(s) };
}

// total = base + count * each, or err::size_error on overflow
inline err::code checked_size(const size_type base, const size_type count, const size_type each, size_type& total) noexcept
{
    if (each != 0 && count > (npos - base) / each)
    {
        return err::size_error;
    }
    total = base + count * each;
    return err::none;
}

template <typename C>
C* append(C* dst, const C* src, const size_type count) noexcept
{
    if (count)
    {
        copy_n(dst, src, count);
    }
    return dst + count;
}

template <typename O, typename C = typename O::value_type>
err::code assign(const C* s, const size_type size, O& out)
{
    const err::code e = try_resize(out, size);
    if (e == err::none && size)
    {
        append(mutable_data(out), s, size);
    }
    return e;
}

// An empty old value inserts the new value before, between and after all characters.
template <typename O, typename C = typename O::value_type>
err::code replace_into(const text<C> s, const text<C> from, const text<C> to, O& out)
{
    using Tr = typename O::traits_type;

    const size_type matches = from.size ? count<Tr>(s.data, s.size, from.data, from.size) : s.size + 1;

    size_type total = 0;
    err::code e = checked_size(s.size - (from.size ? matches * from.size : 0), matches, to.size, total);
    if (e == err::none)
    {
        e = try_resize(out, total);
    }
    if (e != err::none || total == 0)
    {
        return e;
    }

    C* dst = mutable_data(out);
    size_type pos = 0;

    for (size_type i = 0; i < matches; ++i)
    {
        const size_type at = from.size ? find<Tr>(s.data, s.size, pos, from.data, from.size) : i;
        dst = append(dst, s.data + pos, at - pos);
        dst = append(dst, to.data, to.size);
        pos = at + from.size;
    }

    append(dst, s.data + pos, s.size - pos);
    return err::none;
}

} // namespace detail

//=========================================================================
// remove
//=========================================================================

template <typename S, typename C, VX_REQUIRES(detail::is_char_of<S, C>::value)>
err::code remove(S& s, const C c)
{
    if (s.size() == 0)
    {
        return err::none;
    }
    auto* const data = mutable_data(s);
    auto* const end = range::remove(data, s.size(), c);
    return try_resize(s, static_cast<size_type>(end - data));
}

template <typename O, VX_REQUIRES(traits::is_mutable_string_like<O>::value)>
err::code remove_copy(const typename O::value_type* s, const size_type size, const typename O::value_type c, O& out)
{
    const err::code e = detail::assign(s, size, out);
    return e == err::none ? remove(out, c) : e;
}

template <typename S, typename C, typename O, VX_REQUIRES(detail::is_text<O, S>::value&& detail::is_char_of<O, C>::value)>
err::code remove_copy(const S& s, const C c, O& out)
{
    const auto t = detail::as_text<O>(s);
    return remove_copy(t.data, t.size, c, out);
}

template <typename S, typename V, typename O, VX_REQUIRES(detail::is_text<O, S>::value&& detail::is_text<O, V>::value)>
err::code remove_copy(const S& s, const V& value, O& out)
{
    const auto v = detail::as_text<O>(value);
    const auto t = detail::as_text<O>(s);
    // removing nothing is a plain copy
    return v.size ? detail::replace_into(t, v, { v.data, 0 }, out) : detail::assign(t.data, t.size, out);
}

template <typename S, typename V, VX_REQUIRES(detail::is_text<S, V>::value)>
err::code remove(S& s, const V& value)
{
    S tmp{};
    const err::code e = remove_copy(s, value, tmp);
    if (e == err::none)
    {
        s = vx::move(tmp);
    }
    return e;
}

//=========================================================================
// replace
//=========================================================================

template <typename S, typename F, typename T, typename O, VX_REQUIRES(detail::is_text<O, S>::value&& detail::is_text<O, F>::value&& detail::is_text<O, T>::value)>
err::code replace_copy(const S& s, const F& from, const T& to, O& out)
{
    return detail::replace_into(detail::as_text<O>(s), detail::as_text<O>(from), detail::as_text<O>(to), out);
}

template <typename S, typename F, typename T, VX_REQUIRES(detail::is_text<S, F>::value&& detail::is_text<S, T>::value)>
err::code replace(S& s, const F& from, const T& to)
{
    S tmp{};
    const err::code e = replace_copy(s, from, to, tmp);
    if (e == err::none)
    {
        s = vx::move(tmp);
    }
    return e;
}

} // namespace str
} // namespace vx
