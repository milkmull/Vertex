#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float sin(float x) noexcept
{
    return detail::math_ops::sinf(x);
}

inline double sin(double x) noexcept
{
    return detail::math_ops::sind(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sin(I x) noexcept
{
    return detail::math_ops::sind(static_cast<double>(x));
}

} // namespace math
} // namespace vx
