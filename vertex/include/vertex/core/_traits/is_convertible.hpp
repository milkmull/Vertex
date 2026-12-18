#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_complete_or_exempt.hpp"
// The MSVC intrinsic mapping refers to is_function and is_same.
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/_traits/is_same.hpp"

#if !defined(VX_DETAIL_TRAITS_IS_CONVERTIBLE)
    #include "vertex/core/_traits/declval.hpp"
    #include "vertex/core/_traits/is_array.hpp"
    #include "vertex/core/_traits/is_void.hpp"
    #include "vertex/core/_traits/result_types.hpp"
#endif

namespace vx {
namespace traits {
namespace detail {

template <typename From, typename To>
struct is_convertible_check
{
    static_assert(is_complete_or_exempt<From>::value && is_complete_or_exempt<To>::value,
        "Arguments to is_convertible must be complete types");
};

#if !defined(VX_DETAIL_TRAITS_IS_CONVERTIBLE)

// Fallback for compilers without a convertibility builtin (GCC < 13).
// The conversion From -> To is well-formed if a function taking To by value can
// be called with declval<From>().

// void -> void is convertible; void -> anything else is not.
// Anything -> function or array is never convertible.
template <typename From, typename To, bool = is_void<From>::value || is_function<To>::value || is_array<To>::value>
struct is_convertible_impl
{
    using type = bool_constant<is_void<From>::value && is_void<To>::value>;
};

template <typename From, typename To>
struct is_convertible_impl<From, To, false>
{
    template <typename To1>
    static void test_aux(To1) noexcept;

    template <typename From1, typename To1, typename = decltype(test_aux<To1>(declval<From1>()))>
    static success_type<T> test(int);

    template <typename, typename>
    static failure_type test(...);

    using type = decltype(test<From, To>(0));
};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_CONVERTIBLE)

template <typename T, typename U>
struct is_convertible : private detail::is_convertible_check<T, U>, public bool_constant<VX_DETAIL_TRAITS_IS_CONVERTIBLE(T, U)>
{};

#else

template <typename T, typename U>
struct is_convertible : private detail::is_convertible_check<T, U>, public bool_constant<detail::is_convertible_impl<T, U>::type::value>
{};

#endif

} // namespace traits
} // namespace vx
