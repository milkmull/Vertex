#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float atan(float x) noexcept
{
    return detail::math_ops::atanf(x);
}

inline double atan(double x) noexcept
{
    return detail::math_ops::atand(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double atan(I x) noexcept
{
    return detail::math_ops::atand(static_cast<double>(x));
}

} // namespace math
} // namespace vx
