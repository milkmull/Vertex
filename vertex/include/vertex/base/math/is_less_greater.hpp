#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/bit.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_constant_evaluated.hpp"

namespace vx {
namespace math {

// Quiet comparisons: never raise FE_INVALID at run time, and are false if
// either argument is NaN (except is_less_greater, which is also false for NaN).
// Integer and mixed arguments promote like the other binary functions.

constexpr bool is_less_greater(float x, float y) noexcept
{
    return traits::is_constant_evaluated()
        ? (x < y || x > y)
        : detail::math_ops::islessgreater_f(x, y);
}

constexpr bool is_less_greater(double x, double y) noexcept
{
    return traits::is_constant_evaluated()
        ? (x < y || x > y)
        : detail::math_ops::islessgreater_d(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr bool is_less_greater(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::is_less_greater(static_cast<R>(x), static_cast<R>(y));
}

} // namespace math
} // namespace vx
