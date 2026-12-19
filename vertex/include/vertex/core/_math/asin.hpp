#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float asin(float x) noexcept
{
    return detail::math_ops::asinf(x);
}

inline double asin(double x) noexcept
{
    return detail::math_ops::asind(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double asin(I x) noexcept
{
    return detail::math_ops::asind(static_cast<double>(x));
}

} // namespace math
} // namespace vx
