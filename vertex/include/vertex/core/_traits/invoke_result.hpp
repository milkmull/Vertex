#pragma once

#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_util/invoke_helpers.hpp"

namespace vx {
namespace traits {
namespace detail {

// Same shape as the other traits: Fn and every Args must satisfy the standard
// precondition. Listed as the first base of invoke_result.
template <typename Fn, typename... Args>
struct invoke_result_check
{
    static_assert(::vx::detail::invoke_detail::invoke_args_ok<Fn, Args...>::value,
        "invoke_result requires Fn and Args to be complete types, cv void, or arrays of unknown bound");
};

// The type of the INVOKE expression, or failure_type when it is ill-formed.
struct invoke_result_probe
{
    template <typename Fn, typename... Args>
    static ::vx::detail::invoke_detail::success_type<decltype(invoke_impl(::vx::detail::invoke_detail::invoke_tag_t<Fn, Args...>(), declval<Fn>(), declval<Args>()...))> test(int);

    template <typename...>
    static ::vx::detail::invoke_detail::failure_type test(...);
};

template <typename Fn, typename... Args>
struct invoke_result_object
{
    using type = decltype(invoke_result_probe::test<Fn, Args...>(0));
};

} // namespace detail

template <typename Fn, typename... Args>
struct invoke_result : private detail::invoke_result_check<Fn, Args...>, public detail::invoke_result_object<Fn, Args...>::type
{};

template <typename Fn, typename... Args>
using invoke_result_t = typename invoke_result<Fn, Args...>::type;

} // namespace traits
} // namespace vx
