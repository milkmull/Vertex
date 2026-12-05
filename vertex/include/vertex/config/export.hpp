#pragma once

//=========================================================================
// DLL Import / Export
//=========================================================================

#if defined(VX_STATIC)

    #define VX_DETAIL_API_EXPORT
    #define VX_DETAIL_API_IMPORT

#elif defined(_WIN32) || defined(__CYGWIN__)

    #define VX_DETAIL_API_EXPORT __declspec(dllexport)
    #define VX_DETAIL_API_IMPORT __declspec(dllimport)

#elif defined(__GNUC__) && (__GNUC__ >= 4)

    #define VX_DETAIL_API_EXPORT __attribute__((visibility("default")))
    #define VX_DETAIL_API_IMPORT __attribute__((visibility("default")))

#else

    #define VX_DETAIL_API_EXPORT
    #define VX_DETAIL_API_IMPORT

#endif

#if defined(VX_BUILDING_SHARED)
    #define VX_API VX_DETAIL_API_EXPORT
#else
    #define VX_API VX_DETAIL_API_IMPORT
#endif
