#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float log1p(float x) noexcept
{
    return detail::math_ops::log1p_f(x);
}

inline double log1p(double x) noexcept
{
    return detail::math_ops::log1p_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log1p(I x) noexcept
{
    return detail::math_ops::log1p_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
