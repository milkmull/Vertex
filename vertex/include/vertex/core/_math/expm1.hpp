#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float expm1(float x) noexcept
{
    return detail::math_ops::expm1f(x);
}

inline double expm1(double x) noexcept
{
    return detail::math_ops::expm1d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double expm1(I x) noexcept
{
    return detail::math_ops::expm1d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
