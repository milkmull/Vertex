#pragma once

#include "vertex/core/_math/traits.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/_math/exp2.hpp"

namespace vx {
namespace math {

// pow2(n) == 2^n.
// Integral: result has the type of n; n must be smaller than the bit width of
// the type (less one for signed types). Floating point: same as exp2.
template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr I pow2(I n) noexcept
{
    return static_cast<I>(static_cast<I>(1) << n);
}

inline float pow2(float x) noexcept
{
    return math::exp2(x);
}

inline double pow2(double x) noexcept
{
    return math::exp2(x);
}

} // namespace math
} // namespace vx
