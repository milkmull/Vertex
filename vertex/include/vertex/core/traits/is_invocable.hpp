#pragma once

#include "vertex/config/feature_detection.hpp"
#include "vertex/core/traits/_common/invoke_helpers.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/traits/invoke_result.hpp"
#include "vertex/core/traits/is_void.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/type_identity.hpp"

namespace vx {
namespace traits {
namespace detail {

// invoke_result_check covers Fn and Args; this adds the R requirement.
template <typename Ret, typename Fn, typename... Args>
struct is_invocable_check
{
    static_assert(::vx::detail::invoke_detail::invoke_args_ok<Fn, Args...>::value,
        "is_invocable requires Fn and Args to be complete types, cv void, or arrays of unknown bound");

    static_assert(::vx::detail::invoke_detail::invoke_arg_ok<Ret>::value,
        "is_invocable_r requires R to be a complete type, cv void, or an array of unknown bound");
};

// C++23: binding a reference to a temporary created by the conversion dangles,
// so INVOKE<R> is ill-formed. Older compilers lack the builtin and accept it.
#if VX_HAS_BUILTIN(__reference_converts_from_temporary)

template <typename To, typename From>
struct is_invocable_dangling : bool_constant<__reference_converts_from_temporary(To, From)>
{};

#else

template <typename To, typename From>
struct is_invocable_dangling : false_type
{};

#endif

// Probe: can the result of INVOKE (From) implicitly convert to To?
//  - test:         conversion is valid and doesn't dangle
//  - test_nothrow: additionally, the conversion is noexcept
struct is_invocable_probe
{
    // Unlike declval this doesn't add an rvalue reference, so it respects
    // guaranteed copy elision.
    template <typename From>
    static From get() noexcept;

    template <typename To>
    static void conv(typename type_identity<To>::type) noexcept;

    template <typename From, typename To, typename = decltype(conv<To>(get<From>()))>
    static bool_constant<!is_invocable_dangling<To, From>::value> test(int);

    template <typename, typename>
    static false_type test(...);

    template <typename From, typename To, typename = decltype(conv<To>(get<From>()))>
    static bool_constant<noexcept(conv<To>(get<From>())) && !is_invocable_dangling<To, From>::value> test_nothrow(int);

    template <typename, typename>
    static false_type test_nothrow(...);
};

// Res is invoke_result<Fn, Args...>, which has no ::type when INVOKE is
// ill-formed.
//  - type:         INVOKE<Ret> is well-formed
//  - nothrow_type: the conversion to Ret is also noexcept
// A cv void Ret accepts any result, so both are true whenever INVOKE is valid.
template <typename Res, typename Ret, typename = void>
struct is_invocable_object
{
    using type = false_type;
    using nothrow_type = false_type;
};

template <typename Res, typename Ret>
struct is_invocable_object<Res, Ret, void_t<typename Res::type>>
{
    using type = typename conditional<is_void<Ret>::value, true_type, decltype(is_invocable_probe::test<typename Res::type, Ret>(0))>::type;
    using nothrow_type = typename conditional<is_void<Ret>::value, true_type, decltype(is_invocable_probe::test_nothrow<typename Res::type, Ret>(0))>::type;
};

template <typename Ret, typename Fn, typename... Args>
struct is_invocable_impl : is_invocable_object<invoke_result<Fn, Args...>, Ret>::type
{};

} // namespace detail

template <typename Fn, typename... Args>
struct is_invocable : private detail::is_invocable_check<void, Fn, Args...>, public bool_constant<detail::is_invocable_impl<void, Fn, Args...>::value>
{};

template <typename Ret, typename Fn, typename... Args>
struct is_invocable_r : private detail::is_invocable_check<Ret, Fn, Args...>, public bool_constant<detail::is_invocable_impl<Ret, Fn, Args...>::value>
{};

} // namespace traits
} // namespace vx
