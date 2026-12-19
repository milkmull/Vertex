#pragma once

#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_pow2(I x) noexcept
{
    return x > static_cast<I>(0) && (x & static_cast<I>(x - 1)) == 0;
}

} // namespace math
} // namespace vx
