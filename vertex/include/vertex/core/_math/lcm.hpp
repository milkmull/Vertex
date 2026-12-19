#pragma once

#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/_math/abs.hpp"
#include "vertex/core/_math/gcd.hpp"

namespace vx {
namespace math {

// lcm(x, 0) == 0. The result is non-negative; overflow is not checked.
template <typename A, typename B, VX_REQUIRES(traits::is_integral<A>::value&& traits::is_integral<B>::value)>
constexpr typename traits::common_type<A, B>::type lcm(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return (a == 0 || b == 0)
        ? static_cast<R>(0)
        : static_cast<R>(math::abs(static_cast<R>(static_cast<R>(a) / math::gcd(a, b))) * math::abs(static_cast<R>(b)));
}

} // namespace math
} // namespace vx
