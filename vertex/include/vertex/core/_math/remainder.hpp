#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float remainder(float x, float y) noexcept
{
    return detail::math_ops::remainderf(x, y);
}

inline double remainder(double x, double y) noexcept
{
    return detail::math_ops::remainderd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> remainder(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::remainder(static_cast<R>(x), static_cast<R>(y));
}

} // namespace math
} // namespace vx
