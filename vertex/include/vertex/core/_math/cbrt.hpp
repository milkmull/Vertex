#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float cbrt(float x) noexcept
{
    return detail::math_ops::cbrtf(x);
}

inline double cbrt(double x) noexcept
{
    return detail::math_ops::cbrtd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double cbrt(I x) noexcept
{
    return detail::math_ops::cbrtd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
