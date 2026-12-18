#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_assignable.hpp"

namespace vx {
namespace traits {
namespace detail {

#if !defined(VX_DETAIL_TRAITS_IS_NOTHROW_ASSIGNABLE)

// If the assignment expression is ill-formed the first overload is dropped and
// the result is false, so no separate is_assignable gate is needed.
struct is_nothrow_assignable_probe
{
    template <typename T, typename U>
    static bool_constant<noexcept(declval<T>() = declval<U>())> test(int);

    template <typename, typename>
    static false_type test(...);
};

template <typename T, typename U>
struct is_nothrow_assignable_impl
{
    using type = decltype(is_nothrow_assignable_probe::test<T, U>(0));
};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_NOTHROW_ASSIGNABLE)

template <typename T, typename U>
struct is_nothrow_assignable : private detail::is_assignable_check<T, U>, public bool_constant<VX_DETAIL_TRAITS_IS_NOTHROW_ASSIGNABLE(T, U)>
{};

#else

template <typename T, typename U>
struct is_nothrow_assignable : private detail::is_assignable_check<T, U>, public bool_constant<detail::is_nothrow_assignable_impl<T, U>::type::value>
{};

#endif

} // namespace traits
} // namespace vx
