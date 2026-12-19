#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float sqrt(float x) noexcept
{
    return detail::math_ops::sqrtf(x);
}

inline double sqrt(double x) noexcept
{
    return detail::math_ops::sqrtd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sqrt(I x) noexcept
{
    return detail::math_ops::sqrtd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
