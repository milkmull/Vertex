#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_complete_or_exempt.hpp"
#include "vertex/core/_traits/result_types.hpp"

namespace vx {
namespace traits {
namespace detail {

template <typename T, typename U>
struct is_assignable_check
{
    static_assert(is_complete_or_exempt<T>::value && is_complete_or_exempt<U>::value,
        "Arguments to is_assignable must be complete types");
};

#if !defined(VX_DETAIL_TRAITS_IS_ASSIGNABLE)

// declval<T>() = declval<U>() is exactly the expression the standard defines.
// Assigning to an rvalue scalar, to an array, to a function or from void is
// ill-formed, so those are false without any special casing. Assigning to an
// rvalue class is allowed (unless the operator is ref-qualified).
struct is_assignable_probe
{
    template <typename T, typename U, typename = decltype(declval<T>() = declval<U>())>
    static success_type<T> test(int);

    template <typename, typename>
    static failure_type test(...);
};

template <typename T, typename U>
struct is_assignable_impl
{
    using type = decltype(is_assignable_probe::test<T, U>(0));
};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_ASSIGNABLE)

template <typename T, typename U>
struct is_assignable : private detail::is_assignable_check<T, U>, public bool_constant<VX_DETAIL_TRAITS_IS_ASSIGNABLE(T, U)>
{};

#else

template <typename T, typename U>
struct is_assignable : private detail::is_assignable_check<T, U>, public bool_constant<detail::is_assignable_impl<T, U>::type::value>
{};

#endif

} // namespace traits
} // namespace vx
