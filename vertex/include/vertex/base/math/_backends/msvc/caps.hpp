#pragma once

// MSVC math intrinsics
//
// Which functions
//   __ceil[f], __floor[f], __round[f], __trunc[f], __copysign[f]
//   Declared in <intrin0.h> for all architectures (x86, x64, ARM, ARM64).
// 
//   MSVC STL issue #1234: declared for all architectures.
//   _MSC_VER 1929: conservative floor (the STL began using them in VS 2019).
//   /clr (_M_CEE): __ceilf and __floorf fail to link (VSO-1663104).
//   CUDA (__CUDACC__): nvcc has mishandled them (STL issues #1885, #6528).
// 
//   Original proposal (full list, incl. __signbitvalue):
//     https://github.com/microsoft/STL/issues/1234
//   STL adoption commit (#1336):
//     https://github.com/microsoft/STL/commit/26bbe2ad50cd7003b8220cfec2bff16dbc032ca8
//   Current <math> and its _HAS_MATH_INTRINSICS gate:
//     https://github.com/microsoft/STL/blob/main/stl/inc/math
//   nvcc breakage from the new intrinsics:
//     https://github.com/microsoft/STL/issues/1885
//   __copysignf broken in nvcc device code:
//     https://github.com/microsoft/STL/issues/6528
//   Classic CRT intrinsics enabled by /Oi (fabs, fmod, exp, log, trig, ...):
//     https://learn.microsoft.com/en-us/cpp/intrinsics/intrinsics-available-on-all-architectures


#if defined(_MSC_VER) && _MSC_VER >= 1929 && !defined(_M_CEE) && !defined(__CUDACC__)
    #define VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_CEILF 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_CEILD 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_FLOORF 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_FLOORD 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_TRUNCF 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_TRUNCD 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_ROUNDF 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_ROUNDD 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_COPYSIGNF 1
#endif

#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED)
    #define VX_DETAIL_MATH_MSVC_HAVE_COPYSIGND 1
#endif

// SSE conversion intrinsics, not available on ARM64EC or x86 without SSE2
#if defined(VX_DETAIL_MATH_MSVC_INTRINSICS_SUPPORTED) && !defined(_M_ARM64EC)

    #if defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        #define VX_DETAIL_MATH_MSVC_HAVE_LRINTF 1
        #define VX_DETAIL_MATH_MSVC_HAVE_LRINTD 1
    #endif

    #if defined(_M_X64)
        #define VX_DETAIL_MATH_MSVC_HAVE_LLRINTF 1
        #define VX_DETAIL_MATH_MSVC_HAVE_LLRINTD 1
    #endif

#endif
