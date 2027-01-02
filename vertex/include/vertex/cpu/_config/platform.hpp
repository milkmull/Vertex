#pragma once

#include "vertex/config/macro.hpp"

// Selects the backend for everything directly in vertex/cpu. Atomics choose theirs in
// vertex/cpu/atomic/_config/platform.hpp.
//
// Each backend is a folder in _backends with the same files: barrier, optimizer and
// pause. Each file defines one type, named after the file and the folder, such as
// barrier_ops_gcc_x86. To add a backend, add its folder and select it here.

//=============================================================================
// Backends
//=============================================================================

#if !defined(VX_CPU_FORCE_GENERIC)

    // Clang is checked before MSVC so that clang-cl uses the GCC style backends. ARM is
    // checked before x86 because ARM64EC also defines the x64 macros.

    #if defined(__clang__) || defined(__GNUC__)

        #if defined(__aarch64__) || defined(__arm64ec__) || defined(__arm__)
            #define VX_DETAIL_CPU_BACKEND gcc_arm
        #elif defined(__i386__) || defined(__x86_64__)
            #define VX_DETAIL_CPU_BACKEND gcc_x86
        #elif defined(__POWERPC__) || defined(__powerpc__) || defined(__PPC__)
            #define VX_DETAIL_CPU_BACKEND gcc_ppc
        #elif defined(__riscv)
            #define VX_DETAIL_CPU_BACKEND gcc_riscv
        #else
            #define VX_DETAIL_CPU_BACKEND gcc
        #endif

    #elif defined(_MSC_VER)

        #if defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC)
            #define VX_DETAIL_CPU_BACKEND msvc_arm
        #elif defined(_M_IX86) || defined(_M_AMD64)
            #define VX_DETAIL_CPU_BACKEND msvc_x86
        #else
            #define VX_DETAIL_CPU_BACKEND msvc
        #endif

    #endif

#endif // !defined(VX_CPU_FORCE_GENERIC)

//=============================================================================
// Fallback
//=============================================================================

#if !defined(VX_DETAIL_CPU_BACKEND)
    #define VX_DETAIL_CPU_BACKEND generic
    #define VX_DETAIL_CPU_BACKEND_GENERIC
#endif

//=============================================================================
// Backend selection
//=============================================================================

#define VX_DETAIL_CPU_BACKEND_PATH(backend, file) <vertex/cpu/_backends/backend/file.hpp>

// Expands to e.g. <vertex/cpu/_backends/gcc_x86/pause.hpp>
#define VX_DETAIL_CPU_BACKEND_HEADER(file) VX_DETAIL_CPU_BACKEND_PATH(VX_DETAIL_CPU_BACKEND, file)

// Expands to e.g. pause_ops_gcc_x86
#define VX_DETAIL_CPU_BACKEND_TYPE(name) VX_CONCAT(name##_, VX_DETAIL_CPU_BACKEND)
