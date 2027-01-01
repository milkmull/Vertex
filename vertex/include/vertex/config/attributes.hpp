#pragma once

#include "vertex/config/feature_detection.hpp"
#include "vertex/config/language.hpp"

//=========================================================================
// Calling Conventions
//=========================================================================

#if defined(_WIN32)

    // Calling conventions (mostly relevant on x86)
    #define VX_STDCALL  __stdcall
    #define VX_CDECL    __cdecl
    #define VX_FASTCALL __fastcall
    #define VX_THISCALL __thiscall

#else

    // Non-Windows: usually ignore calling conventions
    #define VX_STDCALL
    #define VX_CDECL
    #define VX_FASTCALL
    #define VX_THISCALL

#endif

//=========================================================================
// Control Flow & Branch Prediction
//=========================================================================

#if defined(__GNUC__) || defined(__clang__)
    #define VX_LIKELY(expr)   (__builtin_expect(!!(expr), 1))
    #define VX_UNLIKELY(expr) (__builtin_expect(!!(expr), 0))
#else
    // [[likely]] can't be used here: it applies to a statement, and these
    // macros wrap the condition inside the parentheses of an if.
    #define VX_LIKELY(expr)   (expr)
    #define VX_UNLIKELY(expr) (expr)
#endif

//=========================================================================
// Function Attributes
//=========================================================================

#if defined(_MSC_VER)
    #define VX_FORCE_INLINE __forceinline
    #define VX_NO_INLINE    __declspec(noinline)
#elif VX_HAS_GNU_ATTRIBUTE(always_inline)
    #define VX_FORCE_INLINE inline __attribute__((always_inline))
    #define VX_NO_INLINE    __attribute__((noinline))
#else
    #define VX_FORCE_INLINE inline
    #define VX_NO_INLINE
#endif

#if VX_CPP_STANDARD >= 17
    #define VX_NO_DISCARD [[nodiscard]]
#elif defined(_MSC_VER)
    #define VX_NO_DISCARD _Check_return_
#elif VX_HAS_GNU_ATTRIBUTE(warn_unused_result)
    #define VX_NO_DISCARD __attribute__((warn_unused_result))
#else
    #define VX_NO_DISCARD
#endif

#if defined(_MSC_VER)
    #define VX_NO_THROW __declspec(nothrow)
#elif VX_HAS_GNU_ATTRIBUTE(nothrow)
    #define VX_NO_THROW __attribute__((nothrow))
#else
    #define VX_NO_THROW
#endif

#if defined(_MSC_VER)
    #define VX_DEPRECATED(msg) __declspec(deprecated(msg))
#elif VX_HAS_GNU_ATTRIBUTE(deprecated)
    #define VX_DEPRECATED(msg) __attribute__((deprecated(msg)))
#else
    #define VX_DEPRECATED(msg)
#endif

#if defined(_MSC_VER)
    #define VX_NO_ALIAS __declspec(noalias)
#elif VX_HAS_GNU_ATTRIBUTE(noalias)
    #define VX_NO_ALIAS __attribute__((noalias))
#else
    #define VX_NO_ALIAS
#endif

#if VX_CPP_STANDARD >= 11
    #define VX_NO_RETURN [[noreturn]]
#elif defined(_MSC_VER)
    #define VX_NO_RETURN __declspec(noreturn)
#elif VX_HAS_GNU_ATTRIBUTE(noreturn)
    #define VX_NO_RETURN __attribute__((noreturn))
#else
    #define VX_NO_RETURN
#endif

//=========================================================================
// Additional Attributes (Added)
//=========================================================================

#if VX_HAS_GNU_ATTRIBUTE(pure)
    #define VX_PURE __attribute__((pure))
#else
    #define VX_PURE
#endif

#if VX_HAS_GNU_ATTRIBUTE(const)
    #define VX_CONST_FN __attribute__((const))
#else
    #define VX_CONST_FN
#endif

#if VX_HAS_GNU_ATTRIBUTE(hot)
    #define VX_HOT __attribute__((hot))
#else
    #define VX_HOT
#endif

#if VX_HAS_GNU_ATTRIBUTE(cold)
    #define VX_COLD __attribute__((cold))
#else
    #define VX_COLD
#endif

#if defined(_MSC_VER)
    #define VX_RESTRICT __restrict
#elif defined(__GNUC__) || defined(__clang__)
    #define VX_RESTRICT __restrict__
#else
    #define VX_RESTRICT
#endif

//=========================================================================
// Parameter Attributes
//=========================================================================

#if VX_CPP_STANDARD >= 17
    #define VX_MAYBE_UNUSED [[maybe_unused]]
#elif VX_HAS_GNU_ATTRIBUTE(unused)
    #define VX_MAYBE_UNUSED __attribute__((unused))
#else
    #define VX_MAYBE_UNUSED
#endif

// Marks a parameter that the return value may refer to, so the compiler can
// warn about dangling results. Goes after the parameter name.
#if VX_HAS_CPP_ATTRIBUTE(clang::lifetimebound)
    #define VX_LIFETIMEBOUND [[clang::lifetimebound]]
#elif VX_HAS_CPP_ATTRIBUTE(msvc::lifetimebound)
    #define VX_LIFETIMEBOUND [[msvc::lifetimebound]]
#else
    #define VX_LIFETIMEBOUND
#endif

//=========================================================================
// Language Utilities
//=========================================================================

#if VX_CPP_STANDARD >= 17
    #define VX_FALLTHROUGH [[fallthrough]]
#elif defined(__clang__)
    #define VX_FALLTHROUGH [[clang::fallthrough]]
#elif defined(_MSC_VER)
    #define VX_FALLTHROUGH __fallthrough
#else
    #define VX_FALLTHROUGH \
        do \
        { \
        } while (0)
#endif

//=========================================================================
// Allocator Annotation
//=========================================================================

#ifndef VX_ALLOCATOR
    #if defined(_MSC_VER)
        #define VX_ALLOCATOR __declspec(allocator)
    #elif defined(__GNUC__) || defined(__clang__)
        #define VX_ALLOCATOR __attribute__((malloc))
    #else
        #define VX_ALLOCATOR
    #endif
#endif

//=========================================================================
// Type Attributes
//=========================================================================

#if defined(__GNUC__) || defined(__clang__)
    #define VX_MAY_ALIAS __attribute__((__may_alias__))
#else
    #define VX_MAY_ALIAS
#endif

// Lets an empty member share its address with another member. MSVC ignores the
// standard attribute, so it needs its own.
#if VX_HAS_CPP_ATTRIBUTE(msvc::no_unique_address)
    #define VX_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#elif defined(__clang__) && !defined(_MSC_VER) && VX_HAS_GNU_ATTRIBUTE(no_unique_address)
    // The standard spelling warns before C++20
    #define VX_NO_UNIQUE_ADDRESS __attribute__((no_unique_address))
#elif !defined(_MSC_VER) && VX_HAS_CPP_ATTRIBUTE(no_unique_address)
    #define VX_NO_UNIQUE_ADDRESS [[no_unique_address]]
#else
    #define VX_NO_UNIQUE_ADDRESS
#endif

// MSVC only applies the empty base optimization to the first empty base unless
// the class is marked: class VX_EMPTY_BASES derived : a, b
#if defined(_MSC_VER)
    #define VX_EMPTY_BASES __declspec(empty_bases)
#else
    #define VX_EMPTY_BASES
#endif

//=========================================================================
// Assume
//=========================================================================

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
// Debug Break
//=========================================================================

// Stops in the debugger. Without one, the process normally crashes. To end the
// process on purpose, use vx::err::fail_fast.
#if defined(_MSC_VER)
    #define VX_DEBUG_BREAK() __debugbreak()
#elif VX_HAS_BUILTIN(__builtin_debugtrap)
    #define VX_DEBUG_BREAK() __builtin_debugtrap()
#elif defined(__GNUC__) && (defined(__i386__) || defined(__x86_64__))
    #define VX_DEBUG_BREAK() __asm__ volatile("int3")
#elif defined(__GNUC__)
    #define VX_DEBUG_BREAK() __builtin_trap()
#else
    #define VX_DEBUG_BREAK() (*static_cast<volatile int*>(nullptr) = 0)
#endif

//=========================================================================
// Unreachable
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_unreachable) || defined(__GNUC__)
    #define VX_UNREACHABLE() __builtin_unreachable()
#elif defined(_MSC_VER)
    #define VX_UNREACHABLE() __assume(0)
#else
    #define VX_UNREACHABLE() static_cast<void>(0)
#endif
