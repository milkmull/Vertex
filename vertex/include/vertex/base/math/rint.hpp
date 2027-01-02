#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

// rounds using the current rounding mode (ties to even by default)

inline float rint(float x) noexcept
{
    return detail::math_ops::rint_f(x);
}

inline double rint(double x) noexcept
{
    return detail::math_ops::rint_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double rint(I x) noexcept
{
    return detail::math_ops::rint_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
