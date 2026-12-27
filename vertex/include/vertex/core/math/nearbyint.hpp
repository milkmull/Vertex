#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

// like rint, but never raises the inexact exception

inline float nearbyint(float x) noexcept
{
    return detail::math_ops::nearbyint_f(x);
}

inline double nearbyint(double x) noexcept
{
    return detail::math_ops::nearbyint_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double nearbyint(I x) noexcept
{
    return detail::math_ops::nearbyint_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
