#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

// rounds using the current rounding mode (ties to even by default)
// the result is unspecified if it does not fit in the return type

inline long lrint(float x) noexcept
{
    return detail::math_ops::lrint_f(x);
}

inline long lrint(double x) noexcept
{
    return detail::math_ops::lrint_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline long lrint(I x) noexcept
{
    return detail::math_ops::lrint_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
