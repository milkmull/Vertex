#pragma once

#include "vertex/core/math/_backends/msvc/caps.hpp"

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #include <intrin.h>
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_CEILF)
    #define VX_DETAIL_MATH_MSVC_CEILF(x) __ceilf((x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_CEILD)
    #define VX_DETAIL_MATH_MSVC_CEILD(x) __ceil((x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_FLOORF)
    #define VX_DETAIL_MATH_MSVC_FLOORF(x) __floorf((x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_FLOORD)
    #define VX_DETAIL_MATH_MSVC_FLOORD(x) __floor((x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_TRUNCF)
    #define VX_DETAIL_MATH_MSVC_TRUNCF(x) __truncf((x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_TRUNCD)
    #define VX_DETAIL_MATH_MSVC_TRUNCD(x) __trunc((x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_ROUNDF)
    #define VX_DETAIL_MATH_MSVC_ROUNDF(x) __roundf((x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_ROUNDD)
    #define VX_DETAIL_MATH_MSVC_ROUNDD(x) __round((x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_COPYSIGNF)
    #define VX_DETAIL_MATH_MSVC_COPYSIGNF(x, y) __copysignf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_COPYSIGND)
    #define VX_DETAIL_MATH_MSVC_COPYSIGND(x, y) __copysign((x), (y))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_LRINTF)
    #define VX_DETAIL_MATH_MSVC_LRINTF(x) static_cast<long>(_mm_cvtss_si32(_mm_set_ss(x)))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_LRINTD)
    #define VX_DETAIL_MATH_MSVC_LRINTD(x) static_cast<long>(_mm_cvtsd_si32(_mm_set_sd(x)))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_LLRINTF)
    #define VX_DETAIL_MATH_MSVC_LLRINTF(x) _mm_cvtss_si64(_mm_set_ss(x))
#endif

#if defined(VX_DETAIL_MATH_MSVC_HAVE_LLRINTD)
    #define VX_DETAIL_MATH_MSVC_LLRINTD(x) _mm_cvtsd_si64(_mm_set_sd(x))
#endif
