#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float ceil(float x) noexcept
{
    return detail::math_ops::ceilf(x);
}

inline double ceil(double x) noexcept
{
    return detail::math_ops::ceild(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double ceil(I x) noexcept
{
    return detail::math_ops::ceild(static_cast<double>(x));
}

} // namespace math
} // namespace vx
