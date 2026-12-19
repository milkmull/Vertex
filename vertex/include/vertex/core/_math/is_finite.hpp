#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/_float/float_bits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_finite(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<float>{ x }.is_finite();
    }
    else
    {
        return detail::math_ops::isfinitef(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_finite(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<double>{ x }.is_finite();
    }
    else
    {
        return detail::math_ops::isfinited(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_finite(I) noexcept
{
    return true;
}

} // namespace math
} // namespace vx
