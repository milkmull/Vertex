#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float atanh(float x) noexcept
{
    return detail::math_ops::atanhf(x);
}

inline double atanh(double x) noexcept
{
    return detail::math_ops::atanhd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double atanh(I x) noexcept
{
    return detail::math_ops::atanhd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
