#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

inline float acosh(float x) noexcept
{
    return detail::math_ops::acosh_f(x);
}

inline double acosh(double x) noexcept
{
    return detail::math_ops::acosh_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double acosh(I x) noexcept
{
    return detail::math_ops::acosh_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
