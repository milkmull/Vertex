#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

inline float fma(float x, float y, float z) noexcept
{
    return detail::math_ops::fma_f(x, y, z);
}

inline double fma(double x, double y, double z) noexcept
{
    return detail::math_ops::fma_d(x, y, z);
}

template <typename A,
    typename B,
    typename C,
    VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value&& detail::is_num<C>::value &&
        !(traits::is_same<A, B>::value && traits::is_same<B, C>::value &&
            (traits::is_same<A, float>::value || traits::is_same<A, double>::value)))>
inline detail::promote3_t<A, B, C> fma(A x, B y, C z) noexcept
{
    using R = detail::promote3_t<A, B, C>;
    return math::fma(static_cast<R>(x), static_cast<R>(y), static_cast<R>(z));
}

} // namespace math
} // namespace vx
