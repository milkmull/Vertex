#pragma once

#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/error_result.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_void.hpp"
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

} // namespace str
} // namespace vx
