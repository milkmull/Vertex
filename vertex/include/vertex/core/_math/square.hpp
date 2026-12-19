#pragma once

#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

// Same type in, same type out (no promotion to double).
template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr T square(T x) noexcept
{
    return static_cast<T>(x * x);
}

} // namespace math
} // namespace vx
