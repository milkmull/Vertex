#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float log2(float x) noexcept
{
    return detail::math_ops::log2_f(x);
}

inline double log2(double x) noexcept
{
    return detail::math_ops::log2_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log2(I x) noexcept
{
    return detail::math_ops::log2_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
