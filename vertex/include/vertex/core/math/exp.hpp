#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float exp(float x) noexcept
{
    return detail::math_ops::exp_f(x);
}

inline double exp(double x) noexcept
{
    return detail::math_ops::exp_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double exp(I x) noexcept
{
    return detail::math_ops::exp_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
