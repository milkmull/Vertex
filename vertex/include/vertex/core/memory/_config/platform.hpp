#pragma once

#include "vertex/config/feature_detection.hpp"
#include "vertex/config/macro.hpp"

//=========================================================================
// backends
//=========================================================================

#if !defined(VX_MEM_FORCE_GENERIC)

    #if defined(__clang__) || defined(__GNUC__)

        #define VX_DETAIL_MEM_COMPILER_BACKEND gcc

    #elif defined(_MSC_VER)

        #define VX_DETAIL_MEM_COMPILER_BACKEND msvc

    #endif

#endif

//=========================================================================
// Fallback
//=========================================================================

#if !defined(VX_DETAIL_MEM_COMPILER_BACKEND) && !defined(VX_DETAIL_MEM_ARCH_BACKEND)
    #define VX_DETAIL_MEM_COMPILER_BACKEND_GENERIC
#endif

//=============================================================================
// Backend header selection
//=============================================================================

#define VX_DETAIL_MEM_BACKEND_PATH(backend, file) <vertex/core/memory/_backends/backend/file.hpp>

#if defined(VX_DETAIL_MEM_COMPILER_BACKEND)
    #define VX_DETAIL_MEM_COMPILER_BACKEND_HEADER(file) VX_DETAIL_MEM_BACKEND_PATH(VX_DETAIL_MEM_COMPILER_BACKEND, file)
#endif

#if defined(VX_DETAIL_MEM_ARCH_BACKEND)
    #define VX_DETAIL_MEM_ARCH_BACKEND_HEADER(file) VX_DETAIL_MEM_BACKEND_PATH(VX_DETAIL_MEM_ARCH_BACKEND, file)
#endif
