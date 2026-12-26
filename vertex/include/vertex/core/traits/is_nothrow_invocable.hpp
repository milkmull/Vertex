#pragma once

#include "vertex/core/traits/_common/invoke_helpers.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/invoke_result.hpp"
#include "vertex/core/traits/is_invocable.hpp"

namespace vx {
namespace traits {
namespace detail {

// Probe: is the INVOKE expression itself noexcept? An ill-formed call is a
// substitution failure and therefore false.
struct is_nothrow_invocable_probe
{
    template <typename Fn, typename... Args>
    static bool_constant<noexcept(::vx::detail::invoke_detail::invoke_impl(::vx::detail::invoke_detail::invoke_tag_t<Fn, Args...>(), declval<Fn>(), declval<Args>()...))> test(int);

    template <typename...>
    static false_type test(...);
};

// Both the call and the conversion to Ret must be noexcept. Each side is false
// on its own when INVOKE is ill-formed.
template <typename Ret, typename Fn, typename... Args>
struct is_nothrow_invocable_object
{
    using call_type = decltype(is_nothrow_invocable_probe::test<Fn, Args...>(0));

    using type = bool_constant<
        is_invocable_object<
            invoke_result<Fn, Args...>,
            Ret>::nothrow_type::value &&
        call_type::value>;
};

template <typename Ret, typename Fn, typename... Args>
struct is_nothrow_invocable_impl : is_nothrow_invocable_object<Ret, Fn, Args...>::type
{};

} // namespace detail

template <typename Fn, typename... Args>
struct is_nothrow_invocable : private detail::is_invocable_check<void, Fn, Args...>, public bool_constant<detail::is_nothrow_invocable_impl<void, Fn, Args...>::value>
{};

template <typename Ret, typename Fn, typename... Args>
struct is_nothrow_invocable_r : private detail::is_invocable_check<Ret, Fn, Args...>, public bool_constant<detail::is_nothrow_invocable_impl<Ret, Fn, Args...>::value>
{};

} // namespace traits
} // namespace vx
