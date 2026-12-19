#pragma once

#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

// -1, 0 or +1 in the type of the argument. sign(+-0.0) == 0 and sign(NaN) == 0.
template <typename T, VX_REQUIRES(detail::is_num<T>::value&& traits::is_signed<T>::value)>
constexpr T sign(T x) noexcept
{
    return static_cast<T>(static_cast<int>(T(0) < x) - static_cast<int>(x < T(0)));
}

template <typename T, VX_REQUIRES(traits::is_unsigned<T>::value)>
constexpr T sign(T x) noexcept
{
    return static_cast<T>(x != 0);
}

} // namespace math
} // namespace vx
