#pragma once

#include "vertex/base/math/_backends/msvc/caps.hpp"
#include "vertex/base/math/_backends/msvc/intrinsics.hpp"

namespace vx {
namespace math {
namespace detail {

template <typename Base>
struct math_ops_msvc : public Base
{
#if defined(VX_DETAIL_MATH_MSVC_CEILF)

    static float ceil_f(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_CEILF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_CEILD)

    static double ceil_d(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_CEILD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_FLOORF)

    static float floor_f(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_FLOORF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_FLOORD)

    static double floor_d(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_FLOORD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_TRUNCF)

    static float trunc_f(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_TRUNCF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_TRUNCD)

    static double trunc_d(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_TRUNCD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_ROUNDF)

    static float round_f(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_ROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_ROUNDD)

    static double round_d(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_ROUNDD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_COPYSIGNF)

    static float copysign_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_MSVC_COPYSIGNF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_COPYSIGND)

    static double copysign_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_MSVC_COPYSIGND(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_LRINTF)

    static long lrint_f(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_LRINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_LRINTD)

    static long lrint_d(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_LRINTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_LLRINTF)

    static long long llrint_f(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_LLRINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_LLRINTD)

    static long long llrint_d(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_LLRINTD(x);
    }

#endif
};

template <typename Base>
struct math_compiler_ops : math_ops_msvc<Base>
{};

} // namespace detail
} // namespace math
} // namespace vx
