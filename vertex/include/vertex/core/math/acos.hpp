#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float acos(float x) noexcept
{
    return detail::math_ops::acos_f(x);
}

inline double acos(double x) noexcept
{
    return detail::math_ops::acos_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double acos(I x) noexcept
{
    return detail::math_ops::acos_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
