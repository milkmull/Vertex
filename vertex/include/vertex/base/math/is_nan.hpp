#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/float/float_bits.hpp"
#include "vertex/base/bit.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_constant_evaluated.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_nan(float x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return float_bits<float>{ x }.is_nan();
    }
    else
    {
        return detail::math_ops::isnan_f(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_nan(double x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return float_bits<double>{ x }.is_nan();
    }
    else
    {
        return detail::math_ops::isnan_d(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_nan(I) noexcept
{
    return false;
}

} // namespace math
} // namespace vx
