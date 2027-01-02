#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

inline float log10(float x) noexcept
{
    return detail::math_ops::log10_f(x);
}

inline double log10(double x) noexcept
{
    return detail::math_ops::log10_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log10(I x) noexcept
{
    return detail::math_ops::log10_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
