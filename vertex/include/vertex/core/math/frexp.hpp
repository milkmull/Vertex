#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float frexp(float x, int* exp) noexcept
{
    return detail::math_ops::frexp_f(x, exp);
}

inline double frexp(double x, int* exp) noexcept
{
    return detail::math_ops::frexp_d(x, exp);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double frexp(I x, int* exp) noexcept
{
    return detail::math_ops::frexp_d(static_cast<double>(x), exp);
}

} // namespace math
} // namespace vx
