#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"

namespace vx {
namespace math {

// Quiet comparisons: never raise FE_INVALID at run time, and are false if
// either argument is NaN (except is_less_greater, which is also false for NaN).
// Integer and mixed arguments promote like the other binary functions.

constexpr bool is_greater_equal(float x, float y) noexcept
{
    return traits::is_constant_evaluated() ? (x >= y) : detail::math_ops::isgreaterequal_f(x, y);
}

constexpr bool is_greater_equal(double x, double y) noexcept
{
    return traits::is_constant_evaluated() ? (x >= y) : detail::math_ops::isgreaterequal_d(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr bool is_greater_equal(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::is_greater_equal(static_cast<R>(x), static_cast<R>(y));
}

} // namespace math
} // namespace vx
