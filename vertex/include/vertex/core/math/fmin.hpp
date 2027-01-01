#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"

namespace vx {
namespace math {

// If exactly one argument is NaN, the other is returned.
constexpr float fmin(float x, float y) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return (x != x) ? y : ((y != y) ? x : ((y < x) ? y : x));
    }

    return detail::math_ops::min_f(x, y);
}

constexpr double fmin(double x, double y) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return (x != x) ? y : ((y != y) ? x : ((y < x) ? y : x));
    }

    return detail::math_ops::min_d(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr detail::promote_t<A, B> fmin(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::fmin(static_cast<R>(x), static_cast<R>(y));
}

} // namespace math
} // namespace vx
