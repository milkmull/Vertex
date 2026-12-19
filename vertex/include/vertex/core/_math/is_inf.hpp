#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/_float/float_bits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_inf(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<float>{ x }.is_inf();
    }
    else
    {
        return detail::math_ops::isinff(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_inf(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<double>{ x }.is_inf();
    }
    else
    {
        return detail::math_ops::isinfd(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_inf(I) noexcept
{
    return false;
}

} // namespace math
} // namespace vx
