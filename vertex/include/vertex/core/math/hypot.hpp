#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float hypot(float x, float y) noexcept
{
    return detail::math_ops::hypot_f(x, y);
}

inline double hypot(double x, double y) noexcept
{
    return detail::math_ops::hypot_d(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> hypot(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::hypot(static_cast<R>(x), static_cast<R>(y));
}

} // namespace math
} // namespace vx
