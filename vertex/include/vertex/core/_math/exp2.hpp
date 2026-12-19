#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float exp2(float x) noexcept
{
    return detail::math_ops::exp2f(x);
}

inline double exp2(double x) noexcept
{
    return detail::math_ops::exp2d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double exp2(I x) noexcept
{
    return detail::math_ops::exp2d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
