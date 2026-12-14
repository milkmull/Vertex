#pragma once

#include "vertex/config/feature_detection.hpp"
#include "vertex/config/macro.hpp"

//=========================================================================
// backends
//=========================================================================

#if !defined(VX_MATH_FORCE_GENERIC)

    // clang is checked first, so clang-cl uses the gcc backend
    #if defined(__clang__) || defined(__GNUC__)

        #define VX_DETAIL_MATH_COMPILER_BACKEND gcc

    #elif defined(_MSC_VER)

        #define VX_DETAIL_MATH_COMPILER_BACKEND msvc

    #endif

#endif

//=============================================================================
// Backend header selection
//=============================================================================

#define VX_DETAIL_MATH_BACKEND_PATH(backend, file) <vertex/core/_math/_backends/backend/file.hpp>

#if defined(VX_DETAIL_MATH_COMPILER_BACKEND)
    #define VX_DETAIL_MATH_COMPILER_BACKEND_HEADER(file) VX_DETAIL_MATH_BACKEND_PATH(VX_DETAIL_MATH_COMPILER_BACKEND, file)
#endif
