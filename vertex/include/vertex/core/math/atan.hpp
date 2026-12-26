#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float atan(float x) noexcept
{
    return detail::math_ops::atan_f(x);
}

inline double atan(double x) noexcept
{
    return detail::math_ops::atan_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double atan(I x) noexcept
{
    return detail::math_ops::atan_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
