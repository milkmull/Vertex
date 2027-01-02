#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/float/float_bits.hpp"
#include "vertex/base/bit.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_constant_evaluated.hpp"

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
