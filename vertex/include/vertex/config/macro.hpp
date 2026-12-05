#pragma once

//=============================================================================
// String and concatenation utilities
//=============================================================================

#define VX_DETAIL_STRINGIFY(x) #x
#define VX_STRINGIFY(x)        VX_DETAIL_STRINGIFY(x)

#define VX_DETAIL_CONCAT(a, b) a##b
#define VX_CONCAT(a, b)        VX_DETAIL_CONCAT(a, b)

//=============================================================================
// Pragma utilities
//=============================================================================

// Emits a pragma from inside a macro (a #pragma directive can't appear in a
// macro body). The argument is the pragma text without the word "pragma", and
// it is not macro-expanded:
//   VX_PRAGMA(clang diagnostic push)
//   VX_PRAGMA(warning(disable : 4996))      // MSVC only
// Expands to nothing on compilers with neither __pragma nor _Pragma.
// Use it without a trailing semicolon.

#if defined(_MSC_VER) && !defined(__clang__)
    #define VX_PRAGMA(x) __pragma(x)
#elif defined(__GNUC__) || defined(__clang__)
    #define VX_PRAGMA(x) _Pragma(#x)
#else
    #define VX_PRAGMA(x)
#endif

//=============================================================================
// Bit and index utilities
//=============================================================================

#define VX_BIT32(i) (1U << (i))
#define VX_BIT64(i) (1ULL << (i))

//=========================================================================
// Parameter Attributes
//=========================================================================

#define VX_UNUSED(x)          (static_cast<void>(x))
#define VX_EMPTY_EXPRESSION() VX_UNUSED(0)
