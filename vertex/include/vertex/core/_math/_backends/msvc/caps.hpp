#pragma once

// The <cmath> intrinsics cannot be probed (VX_HAS_BUILTIN does not see them),
// so availability is derived here instead of from the STL's private
// _HAS_CMATH_INTRINSICS. This backend is only selected for cl.exe.
//
// - MSVC STL issue #1234: declared for all architectures.
// - _MSC_VER 1929: conservative floor (the STL began using them in VS 2019).
// - /clr (_M_CEE): __ceilf and __floorf fail to link (VSO-1663104).
// - CUDA (__CUDACC__): nvcc has mishandled them (STL issues #1885, #6528).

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
