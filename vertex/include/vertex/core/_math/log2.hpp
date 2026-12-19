#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float log2(float x) noexcept
{
    return detail::math_ops::log2f(x);
}

inline double log2(double x) noexcept
{
    return detail::math_ops::log2d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log2(I x) noexcept
{
    return detail::math_ops::log2d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
