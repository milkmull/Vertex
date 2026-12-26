#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float modf(float x, float* iptr) noexcept
{
    return detail::math_ops::modf_f(x, iptr);
}

inline double modf(double x, double* iptr) noexcept
{
    return detail::math_ops::modf_d(x, iptr);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double modf(I x, double* iptr) noexcept
{
    return detail::math_ops::modf_d(static_cast<double>(x), iptr);
}

} // namespace math
} // namespace vx
