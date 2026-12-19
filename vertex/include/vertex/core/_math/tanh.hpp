#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float tanh(float x) noexcept
{
    return detail::math_ops::tanhf(x);
}

inline double tanh(double x) noexcept
{
    return detail::math_ops::tanhd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double tanh(I x) noexcept
{
    return detail::math_ops::tanhd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
