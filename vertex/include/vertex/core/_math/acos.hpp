#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float acos(float x) noexcept
{
    return detail::math_ops::acosf(x);
}

inline double acos(double x) noexcept
{
    return detail::math_ops::acosd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double acos(I x) noexcept
{
    return detail::math_ops::acosd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
