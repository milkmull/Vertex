#pragma once

#include "vertex/core/requires.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/make_void.hpp"

namespace vx {
namespace str {
namespace detail {

template <typename S, typename = void>
struct has_mutable_data : traits::false_type
{};

template <typename S>
struct has_mutable_data<S, traits::void_t<decltype(traits::declval<S&>().data())>>
    : traits::is_same<decltype(traits::declval<S&>().data()), typename S::value_type*>
{};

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

} // namespace str
} // namespace vx
