#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float asin(float x) noexcept
{
    return detail::math_ops::asin_f(x);
}

inline double asin(double x) noexcept
{
    return detail::math_ops::asin_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double asin(I x) noexcept
{
    return detail::math_ops::asin_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
