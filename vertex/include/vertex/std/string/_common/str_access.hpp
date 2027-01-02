#pragma once

#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/error_result.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/is_void.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/base/types.hpp"

namespace vx {
namespace str {
namespace detail {

template <typename S, typename = void>
struct has_mutable_data : traits::false_type
{};

// clang-format off
template <typename S>
struct has_mutable_data<S, traits::void_t<decltype(traits::declval<S&>().data())>>
    : traits::is_same<decltype(traits::declval<S&>().data()), typename S::value_type*>
{};
// clang-format on

} // namespace detail

// Writable pointer to a string's characters.
template <typename S, VX_REQUIRES(detail::has_mutable_data<S>::value)>
typename S::value_type* mutable_data(S& s) noexcept
{
    return s.data();
}

// data() is const (std::basic_string before C++17).
template <typename S, VX_REQUIRES(!detail::has_mutable_data<S>::value)>
typename S::value_type* mutable_data(S& s) noexcept
{
    return &s[0];
}

// resize() with an error result, for every way that resize() can report failure.
// Returning nothing, like std::basic_string, counts as success.
template <typename S>
error try_resize(S& s, const size_t n)
{
    if constexpr (traits::is_void<decltype(s.resize(n))>::value)
    {
        s.resize(n);
        return err::none;
    }
    else
    {
        return err::to_error(s.resize(n));
    }
}

namespace detail {

template <typename S, typename = void>
struct has_grow_for_overwrite : traits::false_type
{};

template <typename S>
struct has_grow_for_overwrite<S, traits::void_t<decltype(traits::declval<S&>().grow_for_overwrite(size_t{})), decltype(traits::declval<S&>().shrink(size_t{}))>> : traits::true_type
{};

} // namespace detail

// try_resize for when every character is written next. Does not fill the new ones if the
// string has grow_for_overwrite() and shrink().
template <typename S>
error try_resize_for_overwrite(S& s, const size_t n)
{
    if constexpr (detail::has_grow_for_overwrite<S>::value)
    {
        if (n <= s.size())
        {
            s.shrink(n);
            return err::none;
        }
        return err::to_error(s.grow_for_overwrite(n));
    }
    else
    {
        return str::try_resize(s, n);
    }
}

} // namespace str
} // namespace vx
