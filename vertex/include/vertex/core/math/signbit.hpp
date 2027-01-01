#pragma once

#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/float/float_bits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR bool signbit(float x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return float_bits<float>{ x }.sign();
    }
    else
    {
        return detail::math_ops::signbit_f(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool signbit(double x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return float_bits<double>{ x }.sign();
    }
    else
    {
        return detail::math_ops::signbit_d(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_signed_int<I>::value)>
constexpr bool signbit(I x) noexcept
{
    return x < 0;
}

template <typename I, VX_REQUIRES(traits::is_unsigned_int<I>::value)>
constexpr bool signbit(I) noexcept
{
    return false;
}

} // namespace math
} // namespace vx
