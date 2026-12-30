#pragma once

#include "vertex/core/error/error_code.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/types.hpp"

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

namespace detail {

template <typename R>
struct resize_result;

template <>
struct resize_result<bool>
{
    static error get(bool ok) noexcept
    {
        return ok ? err::none : err::out_of_memory;
    }
};

template <>
struct resize_result<err::code>
{
    static error get(err::code e) noexcept
    {
        return e;
    }
};

template <>
struct resize_result<error>
{
    static error get(error e) noexcept
    {
        return e;
    }
};

template <>
struct resize_result<success>
{
    static error get(success s) noexcept
    {
        return s;
    }
};

template <typename S, typename R = decltype(traits::declval<S&>().resize(size_t{}))>
struct resizer
{
    static error apply(S& s, size_t n)
    {
        return resize_result<R>::get(s.resize(n));
    }
};

// std strings: resize() returns nothing and counts as success.
template <typename S>
struct resizer<S, void>
{
    static error apply(S& s, size_t n)
    {
        s.resize(n);
        return err::none;
    }
};

} // namespace detail

// resize() with an error result, for resize() returning void, bool, err::code or error.
template <typename S>
error try_resize(S& s, const size_t n)
{
    return detail::resizer<S>::apply(s, n);
}

} // namespace str
} // namespace vx
