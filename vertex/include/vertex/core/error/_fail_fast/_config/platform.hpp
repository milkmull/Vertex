#pragma once

//=============================================================================
// architecture-specific backends
//=============================================================================

// None yet. Define VX_DETAIL_FAIL_FAST_ARCH_BACKEND here to add one.

//=============================================================================
// compiler-based backends
//=============================================================================

// clang-cl also defines _MSC_VER, so GCC and Clang are checked first.
#if defined(__GNUC__) || defined(__clang__)

    #define VX_DETAIL_FAIL_FAST_COMPILER_BACKEND gcc

#elif defined(_MSC_VER) && _MSC_VER >= 1700

    #define VX_DETAIL_FAIL_FAST_COMPILER_BACKEND msvc

#endif

//=============================================================================
// Backend header selection
//=============================================================================

#if defined(VX_DETAIL_FAIL_FAST_COMPILER_BACKEND)
    #define VX_DETAIL_FAIL_FAST_SELECTED_BACKEND VX_DETAIL_FAIL_FAST_COMPILER_BACKEND
#elif defined(VX_DETAIL_FAIL_FAST_ARCH_BACKEND)
    #define VX_DETAIL_FAIL_FAST_SELECTED_BACKEND VX_DETAIL_FAIL_FAST_ARCH_BACKEND
#else
    #error "vx::err::fail_fast: no backend for this compiler and architecture"
#endif

#define VX_DETAIL_FAIL_FAST_BACKEND_PATH(backend, file) <vertex/core/error/_fail_fast/_backends/backend/file.hpp>

#define VX_DETAIL_FAIL_FAST_SELECTED_BACKEND_HEADER(file) VX_DETAIL_FAIL_FAST_BACKEND_PATH(VX_DETAIL_FAIL_FAST_SELECTED_BACKEND, file)
