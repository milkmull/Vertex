#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float acosh(float x) noexcept
{
    return detail::math_ops::acoshf(x);
}

inline double acosh(double x) noexcept
{
    return detail::math_ops::acoshd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double acosh(I x) noexcept
{
    return detail::math_ops::acoshd(static_cast<double>(x));
}

} // namespace math
} // namespace vx
