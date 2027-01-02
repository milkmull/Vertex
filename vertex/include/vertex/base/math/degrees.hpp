#pragma once

#include "vertex/base/math/constants.hpp"
#include "vertex/base/math/traits.hpp"
#include "vertex/base/requires.hpp"

namespace vx {
namespace math {

template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr typename detail::promote_one<T>::type degrees(T rad) noexcept
{
    using R = typename detail::promote_one<T>::type;
    return static_cast<R>(rad) * constants<R>::rad_to_deg();
}

} // namespace math
} // namespace vx
