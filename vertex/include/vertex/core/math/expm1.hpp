#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float expm1(float x) noexcept
{
    return detail::math_ops::expm1_f(x);
}

inline double expm1(double x) noexcept
{
    return detail::math_ops::expm1_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double expm1(I x) noexcept
{
    return detail::math_ops::expm1_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
