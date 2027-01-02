#pragma once

#include "vertex/base/traits/_config/intrinsics.hpp"
#include "vertex/config/attributes.hpp"

// 1 if is_constant_evaluated is a real check, 0 if it always returns false
#if defined(VX_DETAIL_TRAITS_IS_CONSTANT_EVALUATED)
    #define VX_HAVE_IS_CONSTANT_EVALUATED 1
#else
    #define VX_HAVE_IS_CONSTANT_EVALUATED 0
#endif

namespace vx {
namespace traits {

// True during constant evaluation. Like the standard version, use it in a plain
// if: the condition of an if constexpr is always constant evaluated.
VX_NO_DISCARD VX_FORCE_INLINE constexpr bool is_constant_evaluated() noexcept
{
#if VX_HAVE_IS_CONSTANT_EVALUATED
    return VX_DETAIL_TRAITS_IS_CONSTANT_EVALUATED();
#else
    return false;
#endif
}

} // namespace traits
} // namespace vx
