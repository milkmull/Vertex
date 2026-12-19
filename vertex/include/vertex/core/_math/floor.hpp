#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float floor(float x) noexcept
{
    return detail::math_ops::floorf(x);
}

inline double floor(double x) noexcept
{
    return detail::math_ops::floord(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double floor(I x) noexcept
{
    return detail::math_ops::floord(static_cast<double>(x));
}

} // namespace math
} // namespace vx
