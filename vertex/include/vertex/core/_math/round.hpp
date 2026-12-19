#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float round(float x) noexcept
{
    return detail::math_ops::roundf(x);
}

inline double round(double x) noexcept
{
    return detail::math_ops::roundd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double round(I x) noexcept
{
    return detail::math_ops::roundd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
