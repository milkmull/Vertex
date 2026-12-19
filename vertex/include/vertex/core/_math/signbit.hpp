#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/_float/float_bits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR bool signbit(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<float>{ x }.sign();
    }
    else
    {
        return detail::math_ops::signbitf(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool signbit(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<double>{ x }.sign();
    }
    else
    {
        return detail::math_ops::signbitd(x);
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
