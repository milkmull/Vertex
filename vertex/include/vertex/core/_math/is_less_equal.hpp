#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

// Quiet comparisons: never raise FE_INVALID at run time, and are false if
// either argument is NaN (except is_less_greater, which is also false for NaN).
// Integer and mixed arguments promote like the other binary functions.

constexpr bool is_less_equal(float x, float y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x <= y) : detail::math_ops::islessequalf(x, y);
}

constexpr bool is_less_equal(double x, double y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x <= y) : detail::math_ops::islessequald(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr bool is_less_equal(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::is_less_equal(static_cast<R>(x), static_cast<R>(y));
}

} // namespace math
} // namespace vx
