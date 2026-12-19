#pragma once

#include "vertex/core/_math/constants.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr typename detail::promote_one<T>::type radians(T deg) noexcept
{
    using R = typename detail::promote_one<T>::type;
    return static_cast<R>(deg) * constants<R>::deg_to_rad();
}

} // namespace math
} // namespace vx
