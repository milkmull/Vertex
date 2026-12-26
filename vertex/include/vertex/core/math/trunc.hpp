#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float trunc(float x) noexcept
{
    return detail::math_ops::trunc_f(x);
}

inline double trunc(double x) noexcept
{
    return detail::math_ops::trunc_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double trunc(I x) noexcept
{
    return detail::math_ops::trunc_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
