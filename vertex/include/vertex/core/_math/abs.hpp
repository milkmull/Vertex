#pragma once

#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR float abs(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return x < 0.0f ? -x : x;
    }

    return detail::math_ops::absf(x);
}

VX_DETAIL_BIT_CAST_CONSTEXPR double abs(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return x < 0.0 ? -x : x;
    }

    return detail::math_ops::absd(x);
}

// abs of the minimum value of a signed integer type is undefined.
template <typename I, VX_REQUIRES(traits::is_signed_int<I>::value)>
constexpr I abs(I x) noexcept
{
    return x < 0 ? static_cast<I>(-x) : x;
}

template <typename I, VX_REQUIRES(traits::is_unsigned_int<I>::value)>
constexpr I abs(I x) noexcept
{
    return x;
}

} // namespace math
} // namespace vx
