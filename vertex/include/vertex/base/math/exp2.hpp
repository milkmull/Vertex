#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

inline float exp2(float x) noexcept
{
    return detail::math_ops::exp2_f(x);
}

inline double exp2(double x) noexcept
{
    return detail::math_ops::exp2_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double exp2(I x) noexcept
{
    return detail::math_ops::exp2_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
