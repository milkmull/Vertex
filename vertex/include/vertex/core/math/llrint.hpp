#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

// rounds using the current rounding mode (ties to even by default)
// the result is unspecified if it does not fit in the return type

inline long long llrint(float x) noexcept
{
    return detail::math_ops::llrint_f(x);
}

inline long long llrint(double x) noexcept
{
    return detail::math_ops::llrint_d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline long long llrint(I x) noexcept
{
    return detail::math_ops::llrint_d(static_cast<double>(x));
}

} // namespace math
} // namespace vx
