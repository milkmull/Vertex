#pragma once

// Compiler intrinsics: optimizer hints, traps, compiler-only barriers and the
// Windows interlocked operations.
//
// One construct, different spelling per compiler. Nothing here depends on the
// CPU architecture except the Windows interlocked section, which has to follow
// what the MSVC intrinsics offer per architecture. Other architecture-specific
// operations (hardware fences, CPU pause, prefetch) belong in the atomic/thread
// modules, not in config.
//
//   VX_ASSUME(expr)               optimizer hint; expr must be side-effect free
//                                 and true. Use as a statement only.
//   VX_UNREACHABLE()              control never gets here (UB if it does)
//   VX_GENERATE_TRAP()            abort the process immediately
//   VX_GENERATE_TRAP_CODE(code)   same, with a fast-fail code where supported
//   VX_COMPILER_BARRIER()         stops the compiler reordering memory accesses
//                                 across it. Emits NO CPU fence: it does not
//                                 order anything between threads or cores.
//   VX_INTERLOCKED_*(order, ...)  Windows interlocked operations, only when
//                                 VX_INTERLOCKED_AVAILABLE is defined. See the
//                                 "Windows Interlocked" section.
//
// Requires: VX_HAS_BUILTIN / VX_HAS_CPP_ATTRIBUTE (feature_detection.hpp),
// VX_UNUSED (macro.hpp, must expand to a void expression), VX_CPP_STANDARD
// (language.hpp), VX_OS_WINDOWS (os.hpp).

#include "vertex/config/feature_detection.hpp"
#include "vertex/config/language.hpp"
#include "vertex/config/macro.hpp"
#include "vertex/config/os.hpp"

// Must come before any hand-written declaration of an SDK intrinsic (such as
// __fastfail below). Declaring a noreturn function without noreturn ahead of
// the SDK's own declaration can trigger C2381.
#if defined(_MSC_VER)
    #include <intrin.h>
#endif

//=========================================================================
// Assume
//=========================================================================

// Attribute form is statement-only, so every branch is used as a statement.
// The attribute is only used in C++23 mode to avoid pedantic warnings, even
// though some compilers accept it earlier.
//
// GCC has no __builtin_assume; the conditional form below is the idiom. Note
// that it (unlike the others) evaluates expr, which is another reason expr
// must be side-effect free.

#if (VX_CPP_STANDARD >= 23) && VX_HAS_CPP_ATTRIBUTE(assume)
    #define VX_ASSUME(expr) [[assume(expr)]]
#elif defined(_MSC_VER)
    #define VX_ASSUME(expr) __assume(expr)
#elif VX_HAS_BUILTIN(__builtin_assume)
    #define VX_ASSUME(expr) __builtin_assume(expr)
#elif defined(__GNUC__)
    #define VX_ASSUME(expr) ((expr) ? static_cast<void>(0) : __builtin_unreachable())
#else
    // sizeof is unevaluated: no side effects, no "unused" warnings.
    #define VX_ASSUME(expr) static_cast<void>(sizeof(expr))
#endif

//=========================================================================
// Unreachable
//=========================================================================

// Uses the dedicated intrinsic rather than VX_ASSUME(0): where VX_ASSUME has
// no real implementation (older GCC), VX_ASSUME(0) would be a no-op and
// control would fall through.

#if VX_HAS_BUILTIN(__builtin_unreachable) || defined(__GNUC__)
    #define VX_UNREACHABLE() __builtin_unreachable()
#elif defined(_MSC_VER)
    #define VX_UNREACHABLE() __assume(0)
#else
    #define VX_UNREACHABLE() VX_GENERATE_TRAP()
#endif
