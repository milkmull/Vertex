#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

// atan2(y, x)

inline float atan2(float y, float x) noexcept
{
    return detail::math_ops::atan2f(y, x);
}

inline double atan2(double y, double x) noexcept
{
    return detail::math_ops::atan2d(y, x);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> atan2(A y, B x) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::atan2(static_cast<R>(y), static_cast<R>(x));
}

} // namespace math
} // namespace vx
