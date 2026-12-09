#pragma once

#include "vertex/config/feature_detection.hpp"
#include "vertex/config/macro.hpp"

//=========================================================================
// backends
//=========================================================================

#if !defined(VX_BIT_FORCE_GENERIC)

    #if defined(__clang__) || defined(__GNUC__)

        #define VX_DETAIL_BIT_COMPILER_BACKEND gcc

    #elif defined(_MSC_VER)

        #define VX_DETAIL_BIT_COMPILER_BACKEND msvc

        // ARM is checked first: ARM64EC also defines _M_X64.
        #if defined(_M_ARM64) || defined(_M_ARM64EC) || defined(_M_ARM)
            #define VX_DETAIL_BIT_ARCH_BACKEND msvc_arm
        #elif defined(_M_X64) || defined(_M_AMD64) || defined(_M_IX86)
            #define VX_DETAIL_BIT_ARCH_BACKEND msvc_x86
        #endif

    #endif

#endif

//=========================================================================
// Fallback
//=========================================================================

#if !defined(VX_DETAIL_BIT_COMPILER_BACKEND) && !defined(VX_DETAIL_BIT_ARCH_BACKEND)
    #define VX_DETAIL_BIT_COMPILER_BACKEND_GENERIC
#endif

//=============================================================================
// Backend header selection
//=============================================================================

#define VX_DETAIL_BIT_BACKEND_PATH(backend, file) <vertex/core/_bit/_backends/backend/file.hpp>

#if defined(VX_DETAIL_BIT_COMPILER_BACKEND)
    #define VX_DETAIL_BIT_COMPILER_BACKEND_HEADER(file) VX_DETAIL_BIT_BACKEND_PATH(VX_DETAIL_BIT_COMPILER_BACKEND, file)
#endif

#if defined(VX_DETAIL_BIT_ARCH_BACKEND)
    #define VX_DETAIL_BIT_ARCH_BACKEND_HEADER(file) VX_DETAIL_BIT_BACKEND_PATH(VX_DETAIL_BIT_ARCH_BACKEND, file)
#endif
