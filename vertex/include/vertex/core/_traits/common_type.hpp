#pragma once

#include "vertex/core/_traits/is_complete_or_exempt.hpp"
#include "vertex/core/_traits/decay.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/make_void.hpp"
#include "vertex/core/_traits/result_types.hpp"

namespace vx {
namespace traits {

// Declared up front: the detail helpers recurse through the public trait so
// that user specializations of common_type<T1, T2> are always honored.
template <typename... T>
struct common_type;

template <typename... T>
using common_type_t = typename common_type<T...>::type;

namespace detail {

// Standard precondition: every type must be complete, cv void, or an array of
// unknown bound. Listed as the first base of every common_type specialization.
template <typename... T>
struct common_type_check
{
    static_assert(is_complete_or_exempt_all<T...>::value,
        "common_type requires its arguments to be complete types, cv void, or arrays of unknown bound");
};

// Probe: the type of the conditional operator on the two operands.
//  - test:      false ? declval<T1>() : declval<T2>()
//  - test_cref: the same on const T&, tried when the first form is ill-formed
//               (the C++20 rule; in older modes it only turns a failure into a
//               success, it never changes an existing result)
struct common_type_probe
{
    template <typename T1, typename T2>
    static success_type<decay_t<decltype(false ? declval<T1>() : declval<T2>())>> test(int);

    template <typename, typename>
    static failure_type test(...);

    template <typename T1, typename T2>
    static success_type<decay_t<decltype(false ? declval<const T1&>() : declval<const T2&>())>> test_cref(int);

    template <typename, typename>
    static failure_type test_cref(...);
};

// First attempt succeeded: use it.
template <typename T1, typename T2, typename Result = decltype(common_type_probe::test<T1, T2>(0))>
struct common_type_cond_object
{
    using type = Result;
};

// First attempt failed: fall back to the const T& form (itself possibly
// failure_type, which has no ::type).
template <typename T1, typename T2>
struct common_type_cond_object<T1, T2, failure_type>
{
    using type = decltype(common_type_probe::test_cref<T1, T2>(0));
};

// Two arguments. If decaying changes either type, restart with the decayed
// types through the public trait (so user specializations see them).
// Otherwise the operands are already decayed and the conditional operator
// decides.
template <typename T1, typename T2, typename D1 = decay_t<T1>, typename D2 = decay_t<T2>>
struct common_type_two_impl : common_type<D1, D2>
{};

template <typename T1, typename T2>
struct common_type_two_impl<T1, T2, T1, T2> : common_type_cond_object<T1, T2>::type
{};

// Three or more: reduce the first two, then continue with the rest. No ::type
// if the first reduction has none.
template <typename AlwaysVoid, typename T1, typename T2, typename... Rest>
struct common_type_multi_impl
{};

template <typename T1, typename T2, typename... Rest>
struct common_type_multi_impl<void_t<common_type_t<T1, T2>>, T1, T2, Rest...> : common_type<common_type_t<T1, T2>, Rest...>
{};

} // namespace detail

// Zero arguments: no ::type.
template <>
struct common_type<>
{};

// One argument: same as common_type<T, T>.
template <typename T>
struct common_type<T> : private detail::common_type_check<T>, public common_type<decay_t<T>, decay_t<T>>
{};

// Two arguments.
template <typename T1, typename T2>
struct common_type<T1, T2> : private detail::common_type_check<T1, T2>, public detail::common_type_two_impl<T1, T2>
{};

// Three or more. Starting at three keeps this unambiguous with the
// two-argument specialization without relying on partial ordering.
template <typename T1, typename T2, typename T3, typename... Rest>
struct common_type<T1, T2, T3, Rest...> : private detail::common_type_check<T1, T2, T3, Rest...>, public detail::common_type_multi_impl<void, T1, T2, T3, Rest...>
{};

} // namespace traits
} // namespace vx
