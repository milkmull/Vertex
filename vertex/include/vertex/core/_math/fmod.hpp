#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float fmod(float x, float y) noexcept
{
    return detail::math_ops::fmodf(x, y);
}

inline double fmod(double x, double y) noexcept
{
    return detail::math_ops::fmodd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> fmod(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::fmod(static_cast<R>(x), static_cast<R>(y));
}

} // namespace math
} // namespace vx
