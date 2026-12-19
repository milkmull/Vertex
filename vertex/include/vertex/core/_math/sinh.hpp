#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float sinh(float x) noexcept
{
    return detail::math_ops::sinhf(x);
}

inline double sinh(double x) noexcept
{
    return detail::math_ops::sinhd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sinh(I x) noexcept
{
    return detail::math_ops::sinhd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
