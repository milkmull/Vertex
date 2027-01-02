#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

// computes sin(x) and cos(x) together, s and c must not be null

inline void sincos(float x, float* s, float* c) noexcept
{
    detail::math_ops::sincos_f(x, s, c);
}

inline void sincos(double x, double* s, double* c) noexcept
{
    detail::math_ops::sincos_d(x, s, c);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline void sincos(I x, double* s, double* c) noexcept
{
    detail::math_ops::sincos_d(static_cast<double>(x), s, c);
}

} // namespace math
} // namespace vx
