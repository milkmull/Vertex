#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/float/float_bits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_finite(float x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return float_bits<float>{ x }.is_finite();
    }
    else
    {
        return detail::math_ops::isfinite_f(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_finite(double x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return float_bits<double>{ x }.is_finite();
    }
    else
    {
        return detail::math_ops::isfinite_d(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_finite(I) noexcept
{
    return true;
}

} // namespace math
} // namespace vx
