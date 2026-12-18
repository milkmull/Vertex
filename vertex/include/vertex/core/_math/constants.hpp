#pragma once

#include "vertex/core/_math/traits.hpp"

//==============================================================================
// constant macros
//==============================================================================

#if !defined(VX_MATH_PI)
    #define VX_MATH_PI 3.14159265358979323846264338327950288
#endif

#if !defined(VX_MATH_HALF_PI)
    #define VX_MATH_HALF_PI 1.57079632679489661923132169163975144
#endif

#if !defined(VX_MATH_DEG_TO_RAD)
    #define VX_MATH_DEG_TO_RAD 0.0174532925199432957692369076848861271
#endif

#if !defined(VX_MATH_RAD_TO_DEG)
    #define VX_MATH_RAD_TO_DEG 57.2957795130823208767981548141051703
#endif

#if !defined(VX_MATH_E)
    #define VX_MATH_E 2.71828182845904523536028747135266250
#endif

namespace vx {
namespace math {

//==============================================================================
// constants<T>
//==============================================================================

template <typename T>
struct constants
{
    static_assert(detail::is_fp<T>::value, "constants<T>: T must be supported floating point type");

    static constexpr T pi() noexcept
    {
        return static_cast<T>(VX_MATH_PI);
    }

    static constexpr T half_pi() noexcept
    {
        return static_cast<T>(VX_MATH_HALF_PI);
    }

    static constexpr T deg_to_rad() noexcept
    {
        return static_cast<T>(VX_MATH_DEG_TO_RAD);
    }

    static constexpr T rad_to_deg() noexcept
    {
        return static_cast<T>(VX_MATH_RAD_TO_DEG);
    }

    static constexpr T e() noexcept
    {
        return static_cast<T>(VX_MATH_E);
    }
};

} // namespace math
} // namespace vx
