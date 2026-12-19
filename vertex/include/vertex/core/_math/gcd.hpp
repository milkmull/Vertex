#pragma once

#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/_math/abs.hpp"

namespace vx {
namespace math {

namespace detail {

// Recursive so it stays a single-expression constexpr function (C++11 friendly).
template <typename R>
constexpr R gcd_impl(R a, R b) noexcept
{
    return b == 0 ? a : gcd_impl<R>(b, static_cast<R>(a % b));
}

} // namespace detail

// gcd(0, 0) == 0. The result is non-negative. Passing the minimum value of a
// signed type is undefined (see abs).
template <typename A, typename B, VX_REQUIRES(traits::is_integral<A>::value&& traits::is_integral<B>::value)>
constexpr typename traits::common_type<A, B>::type gcd(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return detail::gcd_impl<R>(math::abs(static_cast<R>(a)), math::abs(static_cast<R>(b)));
}

} // namespace math
} // namespace vx
