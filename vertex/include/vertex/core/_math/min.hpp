#pragma once

#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

template <typename A, typename B, VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value)>
constexpr typename traits::common_type<A, B>::type min(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return (static_cast<R>(b) < static_cast<R>(a)) ? static_cast<R>(b) : static_cast<R>(a);
}

} // namespace math
} // namespace vx
