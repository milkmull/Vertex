#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float trunc(float x) noexcept
{
    return detail::math_ops::truncf(x);
}

inline double trunc(double x) noexcept
{
    return detail::math_ops::truncd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double trunc(I x) noexcept
{
    return detail::math_ops::truncd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
