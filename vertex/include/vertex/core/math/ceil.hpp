#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float ceil(float x) noexcept
{
    return detail::math_ops::ceil_f(x);
}

inline double ceil(double x) noexcept
{
    return detail::math_ops::ceil_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double ceil(I x) noexcept
{
    return detail::math_ops::ceil_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
