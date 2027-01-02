#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

inline float sqrt(float x) noexcept
{
    return detail::math_ops::sqrt_f(x);
}

inline double sqrt(double x) noexcept
{
    return detail::math_ops::sqrt_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sqrt(I x) noexcept
{
    return detail::math_ops::sqrt_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
