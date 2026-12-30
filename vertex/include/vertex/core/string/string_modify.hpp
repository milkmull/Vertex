#pragma once

#include "vertex/core/algorithm/remove.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/string_access.hpp"
#include "vertex/core/string/_common/string_common.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/string/string_utils.hpp"
#include "vertex/core/string/string_view.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_convertible.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/utility.hpp"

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

// A view of a text argument, using the traits of the destination O.
template <typename O>
using text_view = basic_string_view<typename O::value_type, typename O::traits_type>;

template <typename O, typename S, VX_REQUIRES(traits::is_string_compatible<O, S>::value)>
text_view<O> as_text(const S& s) noexcept
{
    return { s.data(), s.size() };
}

template <typename O>
text_view<O> as_text(const typename O::value_type* s) noexcept
{
    return { s };
}

// total = base + count * each, or err::size_error on overflow
inline error checked_size(const size_type base, const size_type count, const size_type each, size_type& total) noexcept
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
error assign(const C* s, const size_type size, O& out)
{
    const error e = try_resize(out, size);
    if (e == err::none && size)
    {
        append(mutable_data(out), s, size);
    }
    return e;
}

// An empty old value inserts the new value before, between and after all characters.
template <typename O, typename C = typename O::value_type>
error replace_into(const text_view<O> s, const text_view<O> from, const text_view<O> to, O& out)
{
    const size_type matches = from.empty() ? s.size() + 1 : str::count(s, from);

    size_type total = 0;
    error e = checked_size(s.size() - (from.empty() ? 0 : matches * from.size()), matches, to.size(), total);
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
        const size_type at = from.empty() ? i : s.find(from, pos);
        dst = append(dst, s.data() + pos, at - pos);
        dst = append(dst, to.data(), to.size());
        pos = at + from.size();
    }

    append(dst, s.data() + pos, s.size() - pos);
    return err::none;
}

} // namespace detail

//=========================================================================
// remove
//=========================================================================

template <typename S, typename C, VX_REQUIRES(detail::is_char_of<S, C>::value)>
error remove(S& s, const C c)
{
    if (s.empty())
    {
        return err::none;
    }

    auto* const data = mutable_data(s);
    auto* const end = range::remove(data, s.size(), c);
    return try_resize(s, static_cast<size_type>(end - data));
}

template <typename S, typename V, VX_REQUIRES(detail::is_text<S, V>::value)>
error remove(S& s, const V& value)
{
    const auto v = detail::as_text<S>(value);
    if (v.empty())
    {
        return err::none;
    }

    S tmp{};
    const error e = detail::replace_into(detail::as_text<S>(s), v, {}, tmp);
    if (e == err::none)
    {
        s = vx::move(tmp);
    }
    return e;
}

//=========================================================================
// replace
//=========================================================================

template <typename S, typename F, typename T, VX_REQUIRES(detail::is_text<S, F>::value&& detail::is_text<S, T>::value)>
error replace(S& s, const F& from, const T& to)
{
    S tmp{};
    const error e = detail::replace_into(
        detail::as_text<S>(s),
        detail::as_text<S>(from),
        detail::as_text<S>(to),
        tmp);

    if (e == err::none)
    {
        s = vx::move(tmp);
    }
    return e;
}

} // namespace str
} // namespace vx
