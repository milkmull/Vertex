#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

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
