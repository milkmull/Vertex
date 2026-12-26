#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float log(float x) noexcept
{
    return detail::math_ops::log_f(x);
}

inline double log(double x) noexcept
{
    return detail::math_ops::log_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log(I x) noexcept
{
    return detail::math_ops::log_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
