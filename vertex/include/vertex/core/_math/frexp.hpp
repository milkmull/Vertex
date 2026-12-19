#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float frexp(float x, int* exp) noexcept
{
    return detail::math_ops::frexpf(x, exp);
}

inline double frexp(double x, int* exp) noexcept
{
    return detail::math_ops::frexpd(x, exp);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double frexp(I x, int* exp) noexcept
{
    return detail::math_ops::frexpd(static_cast<double>(x), exp);
}

} // namespace math
} // namespace vx
