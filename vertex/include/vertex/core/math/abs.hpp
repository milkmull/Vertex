#pragma once

#include "vertex/core/float/float_bits.hpp"
#include "vertex/core/math/_common/math_ops.hpp"
#include "vertex/core/math/traits.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"

namespace vx {
namespace math {
namespace detail {

// constexpr-only: clears exactly the sign bit, so abs(-0.0) == +0.0 and abs(-nan) is a positive nan.
template <typename F>
VX_DETAIL_BIT_CAST_CONSTEXPR F abs_constexpr(F x) noexcept
{
    using uint_type = typename float_bits<F>::uint_type;

    float_bits<F> b(x);
    b.bits = static_cast<uint_type>(b.bits & static_cast<uint_type>(~float_traits<F>::sign_bit_mask));
    return bit::bit_cast<F>(b.bits);
}

} // namespace detail

VX_DETAIL_BIT_CAST_CONSTEXPR float abs(float x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::abs_constexpr<float>(x);
    }

    return detail::math_ops::abs_f(x);
}

VX_DETAIL_BIT_CAST_CONSTEXPR double abs(double x) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::abs_constexpr<double>(x);
    }

    return detail::math_ops::abs_d(x);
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
