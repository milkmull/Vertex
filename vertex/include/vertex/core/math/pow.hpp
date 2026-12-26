#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float pow(float x, float y) noexcept
{
    return detail::math_ops::pow_f(x, y);
}

inline double pow(double x, double y) noexcept
{
    return detail::math_ops::pow_d(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> pow(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::pow(static_cast<R>(x), static_cast<R>(y));
}

} // namespace math
} // namespace vx
