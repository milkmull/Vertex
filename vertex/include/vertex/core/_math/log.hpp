#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float log(float x) noexcept
{
    return detail::math_ops::logf(x);
}

inline double log(double x) noexcept
{
    return detail::math_ops::logd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log(I x) noexcept
{
    return detail::math_ops::logd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
