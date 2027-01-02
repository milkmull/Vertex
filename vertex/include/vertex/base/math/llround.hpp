#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

// rounds halfway cases away from zero
// the result is unspecified if it does not fit in the return type

inline long long llround(float x) noexcept
{
    return detail::math_ops::llround_f(x);
}

inline long long llround(double x) noexcept
{
    return detail::math_ops::llround_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline long long llround(I x) noexcept
{
    return detail::math_ops::llround_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
