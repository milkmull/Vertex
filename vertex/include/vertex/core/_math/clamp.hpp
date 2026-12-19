#pragma once

#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

// Precondition: lo <= hi (not checked). A NaN value is returned unchanged.
template <typename A,
    typename B,
    typename C,
    VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value&& detail::is_num<C>::value)>
constexpr typename traits::common_type<A, B, C>::type clamp(A value, B lo, C hi) noexcept
{
    using R = typename traits::common_type<A, B, C>::type;
    return (static_cast<R>(value) < static_cast<R>(lo))
        ? static_cast<R>(lo)
        : ((static_cast<R>(hi) < static_cast<R>(value)) ? static_cast<R>(hi) : static_cast<R>(value));
}

} // namespace math
} // namespace vx
