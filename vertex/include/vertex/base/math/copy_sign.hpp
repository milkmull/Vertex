#pragma once

#include "vertex/base/math/_common/math_ops.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/float/float_bits.hpp"
#include "vertex/base/float/float_traits.hpp"
#include "vertex/base/bit.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_constant_evaluated.hpp"

namespace vx {
namespace math {

VX_DETAIL_BIT_CAST_CONSTEXPR float copy_sign(float mag, float sgn) noexcept
{
    if (traits::is_constant_evaluated())
    {
        using fb = float_bits<float>;
        using uint_type = typename fb::uint_type;
        return bit::bit_cast<float>(static_cast<uint_type>(
            (fb{ mag }.bits & ~float_traits<float>::sign_bit_mask) |
            (fb{ sgn }.bits & float_traits<float>::sign_bit_mask)));
    }
    else
    {
        return detail::math_ops::copysign_f(mag, sgn);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR double copy_sign(double mag, double sgn) noexcept
{
    if (traits::is_constant_evaluated())
    {
        using fb = float_bits<double>;
        using uint_type = typename fb::uint_type;
        return bit::bit_cast<double>(static_cast<uint_type>(
            (fb{ mag }.bits & ~float_traits<double>::sign_bit_mask) |
            (fb{ sgn }.bits & float_traits<double>::sign_bit_mask)));
    }
    else
    {
        return detail::math_ops::copysign_d(mag, sgn);
    }
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr detail::promote_t<A, B> copy_sign(A mag, B sgn) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::copy_sign(static_cast<R>(mag), static_cast<R>(sgn));
}

} // namespace math
} // namespace vx
