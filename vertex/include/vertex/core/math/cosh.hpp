#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float cosh(float x) noexcept
{
    return detail::math_ops::cosh_f(x);
}

inline double cosh(double x) noexcept
{
    return detail::math_ops::cosh_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double cosh(I x) noexcept
{
    return detail::math_ops::cosh_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
