#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float ldexp(float x, int exp) noexcept
{
    return detail::math_ops::ldexpf(x, exp);
}

inline double ldexp(double x, int exp) noexcept
{
    return detail::math_ops::ldexpd(x, exp);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double ldexp(I x, int exp) noexcept
{
    return detail::math_ops::ldexpd(static_cast<double>(x), exp);
}

} // namespace math
} // namespace vx
