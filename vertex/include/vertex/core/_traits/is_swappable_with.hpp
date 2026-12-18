#pragma once

#include <utility> // std::swap

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/declval.hpp"

namespace vx {
namespace traits {

namespace detail {

// Unqualified swap finds std::swap, plus any user overload through ADL
using std::swap;

template <typename T, typename U>
struct swappable_with_impl
{
private:

    template <typename A, typename B,
        typename = decltype(swap(declval<A>(), declval<B>())),
        typename = decltype(swap(declval<B>(), declval<A>()))>
    static bool_constant<true> test(int);

    template <typename A, typename B>
    static bool_constant<false> test(long);

public:

    using type = decltype(test<T, U>(0));
};

template <typename T, typename U, bool = swappable_with_impl<T, U>::type::value>
struct nothrow_swappable_with_impl : bool_constant<false>
{};

template <typename T, typename U>
struct nothrow_swappable_with_impl<T, U, true>
    : bool_constant<
        noexcept(swap(declval<T>(), declval<U>())) &&
        noexcept(swap(declval<U>(), declval<T>()))>
{};

} // namespace detail

template <typename T, typename U>
struct is_swappable_with : detail::swappable_with_impl<T, U>::type
{};

} // namespace traits
} // namespace vx
