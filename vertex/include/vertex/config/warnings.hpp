#pragma once

#include "vertex/config/macro.hpp"

//=========================================================================
// Warning Control
//=========================================================================

#if defined(__clang__) // includes clang-cl

    #define VX_WARNING_PUSH() VX_PRAGMA(clang diagnostic push)
    #define VX_WARNING_POP()  VX_PRAGMA(clang diagnostic pop)

    #define VX_WARNING_DISABLE_CLANG(name)     VX_PRAGMA(clang diagnostic ignored name)
    #define VX_WARNING_DISABLE_GCC_CLANG(name) VX_PRAGMA(clang diagnostic ignored name)
    #define VX_WARNING_DISABLE_GCC(name)

    #if defined(_MSC_VER) // clang-cl
        #define VX_WARNING_DISABLE_MSVC(number) VX_PRAGMA(warning(disable : number))
    #else
        #define VX_WARNING_DISABLE_MSVC(number)
    #endif

#elif defined(_MSC_VER)

    #define VX_WARNING_PUSH() VX_PRAGMA(warning(push))
    #define VX_WARNING_POP()  VX_PRAGMA(warning(pop))

    #define VX_WARNING_DISABLE_MSVC(number) VX_PRAGMA(warning(disable : number))
    #define VX_WARNING_DISABLE_CLANG(name)
    #define VX_WARNING_DISABLE_GCC(name)
    #define VX_WARNING_DISABLE_GCC_CLANG(name)

#elif defined(__GNUC__)

    #define VX_WARNING_PUSH() VX_PRAGMA(GCC diagnostic push)
    #define VX_WARNING_POP()  VX_PRAGMA(GCC diagnostic pop)

    #define VX_WARNING_DISABLE_GCC(name)       VX_PRAGMA(GCC diagnostic ignored name)
    #define VX_WARNING_DISABLE_GCC_CLANG(name) VX_PRAGMA(GCC diagnostic ignored name)
    #define VX_WARNING_DISABLE_CLANG(name)
    #define VX_WARNING_DISABLE_MSVC(number)

#else

    #define VX_WARNING_PUSH()
    #define VX_WARNING_POP()

    #define VX_WARNING_DISABLE_MSVC(number)
    #define VX_WARNING_DISABLE_CLANG(name)
    #define VX_WARNING_DISABLE_GCC(name)
    #define VX_WARNING_DISABLE_GCC_CLANG(name)

#endif

//=========================================================================
// Convenience: disable the same warning on every supported compiler.
// Defined once in terms of the per-compiler macros above.
//=========================================================================

#define VX_WARNING_DISABLE(name, number) \
    VX_WARNING_DISABLE_MSVC(number) \
    VX_WARNING_DISABLE_GCC_CLANG(name)
