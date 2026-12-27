#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

// rounds halfway cases away from zero
// the result is unspecified if it does not fit in the return type

inline long lround(float x) noexcept
{
    return detail::math_ops::lround_f(x);
}

inline long lround(double x) noexcept
{
    return detail::math_ops::lround_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline long lround(I x) noexcept
{
    return detail::math_ops::lround_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
