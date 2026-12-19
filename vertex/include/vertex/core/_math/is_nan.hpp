#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/_float/float_bits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_nan(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<float>{ x }.is_nan();
    }
    else
    {
        return detail::math_ops::isnanf(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_nan(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<double>{ x }.is_nan();
    }
    else
    {
        return detail::math_ops::isnand(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_nan(I) noexcept
{
    return false;
}

} // namespace math
} // namespace vx
