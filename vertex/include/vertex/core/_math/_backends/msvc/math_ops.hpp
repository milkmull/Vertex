#pragma once

#include "vertex/core/_math/_backends/msvc/caps.hpp"
#include "vertex/core/_math/_backends/msvc/intrinsics.hpp"

namespace vx {
namespace math {
namespace detail {

template <typename Base>
struct math_ops_msvc : public Base
{
#if defined(VX_DETAIL_MATH_MSVC_CEILF)

    static inline float ceilf(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_CEILF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_CEILD)

    static inline double ceild(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_CEILD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_FLOORF)

    static inline float floorf(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_FLOORF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_FLOORD)

    static inline double floord(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_FLOORD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_TRUNCF)

    static inline float truncf(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_TRUNCF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_TRUNCD)

    static inline double truncd(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_TRUNCD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_ROUNDF)

    static inline float roundf(float x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_ROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_ROUNDD)

    static inline double roundd(double x) noexcept
    {
        return VX_DETAIL_MATH_MSVC_ROUNDD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_COPYSIGNF)

    static inline float copysignf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_MSVC_COPYSIGNF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_MSVC_COPYSIGND)

    static inline double copysignd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_MSVC_COPYSIGND(x, y);
    }

#endif
};

template <typename Base>
struct math_compiler_ops : math_ops_msvc<Base>
{};

} // namespace detail
} // namespace math
} // namespace vx
