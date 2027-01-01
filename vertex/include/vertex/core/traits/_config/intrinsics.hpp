#pragma once

#include "vertex/config/compiler.hpp"
#include "vertex/config/feature_detection.hpp"

// Compiler intrinsic mappings for type traits. C++11 or newer only.
// Supported: Clang (incl. clang-cl, icx), GCC 5+, MSVC 2015+ (_MSC_VER >= 1900).
//
// Each VX_* macro is defined only if the compiler provides a usable intrinsic.
// Where a macro is missing, the library falls back to its generic implementation.
// Some macros refer to other traits (is_same, is_destructible, is_function);
// the header using the macro must include those.

#if !defined(VX_TRAITS_DISABLE_INTRINSICS)

    //=============================================================================
    // Shared by all supported compilers
    //=============================================================================

    // Disabled for the CUDA meta-compiler (CUDA < 11 via nvcc + clang host).
    // See https://svn.boost.org/trac/boost/ticket/10694
    #if defined(__CUDACC__) && !defined(__CUDA__) && (__CUDACC_VER_MAJOR__ < 11)
    // no intrinsics
    #elif defined(VX_COMPILER_CLANG) || \
        (defined(VX_COMPILER_GNUC) && (__GNUC__ >= 5)) || \
        (defined(VX_COMPILER_MSVC) && (_MSC_VER >= 1900))

        // Categories
        //#define VX_DETAIL_TRAITS_IS_UNION(T)               __is_union(T)
        #define VX_DETAIL_TRAITS_IS_CLASS(T)               __is_class(T)
        #define VX_DETAIL_TRAITS_IS_ENUM(T)                __is_enum(T)

        // Properties
        #define VX_DETAIL_TRAITS_IS_TRIVIALLY_COPYABLE(T)  __is_trivially_copyable(T)
        #define VX_DETAIL_TRAITS_IS_STANDARD_LAYOUT(T)     __is_standard_layout(T)
        #define VX_DETAIL_TRAITS_IS_EMPTY(T)               __is_empty(T)
        #define VX_DETAIL_TRAITS_IS_POLYMORPHIC(T)         __is_polymorphic(T)
        #define VX_DETAIL_TRAITS_IS_ABSTRACT(T)            __is_abstract(T)
        #define VX_DETAIL_TRAITS_IS_FINAL(T)               __is_final(T)

        #if VX_HAS_BUILTIN(__is_aggregate) || \
            (defined(VX_COMPILER_GNUC) && !defined(VX_COMPILER_CLANG) && (__GNUC__ >= 7)) || \
            (defined(VX_COMPILER_MSVC) && !defined(VX_COMPILER_CLANG) && (_MSC_VER >= 1920))
            #define VX_DETAIL_TRAITS_IS_AGGREGATE(T) __is_aggregate(T)
        #endif

        #define VX_DETAIL_TRAITS_HAS_VIRTUAL_DESTRUCTOR(T) __has_virtual_destructor(T)

        #if defined(VX_COMPILER_MSVC) && !defined(VX_COMPILER_CLANG)
            #define VX_DETAIL_TRAITS_IS_POD(T) (__is_pod(T) && __has_trivial_constructor(T))
        #else
            #define VX_DETAIL_TRAITS_IS_POD(T) __is_pod(T)
        #endif

        // Trivial operations
        #define VX_DETAIL_TRAITS_IS_TRIVIALLY_CONSTRUCTIBLE(...) __is_trivially_constructible(__VA_ARGS__)
        #define VX_DETAIL_TRAITS_IS_TRIVIALLY_ASSIGNABLE(T, U)   __is_trivially_assignable(T, U)

        // Relationships and transformations
        // Like std::is_base_of, this is true for is_base_of<T, T> when T is a non-union class
        #define VX_DETAIL_TRAITS_IS_BASE_OF(T, U)                __is_base_of(T, U)
        #define VX_DETAIL_TRAITS_UNDERLYING_TYPE(T)              __underlying_type(T)

    #endif

//=============================================================================
// Availability varies by compiler and version
//=============================================================================

    #if defined(VX_COMPILER_MSVC) && !defined(VX_COMPILER_CLANG) && (_MSC_VER >= 1900)

        #define VX_DETAIL_TRAITS_IS_CONSTRUCTIBLE(...)         __is_constructible(__VA_ARGS__)
        #define VX_DETAIL_TRAITS_IS_NOTHROW_CONSTRUCTIBLE(...) __is_nothrow_constructible(__VA_ARGS__)
        #define VX_DETAIL_TRAITS_IS_ASSIGNABLE(T, U)           __is_assignable(T, U)
        #define VX_DETAIL_TRAITS_IS_NOTHROW_ASSIGNABLE(T, U)   __is_nothrow_assignable(T, U)
        #define VX_DETAIL_TRAITS_IS_DESTRUCTIBLE(T)            __is_destructible(T)
        #define VX_DETAIL_TRAITS_IS_TRIVIALLY_DESTRUCTIBLE(T)  __is_trivially_destructible(T)
        #define VX_DETAIL_TRAITS_IS_NOTHROW_DESTRUCTIBLE(T)    __is_nothrow_destructible(T)
        #define VX_DETAIL_TRAITS_IS_CONVERTIBLE(T, U) \
            ((__is_convertible_to(T, U) || (is_same<T, U>::value && !is_function<U>::value)) && !__is_abstract(U))

    // No ALIGNMENT_OF: __alignof is wrong if the default was changed with /Zp

    #elif defined(VX_COMPILER_CLANG) || defined(VX_COMPILER_GNUC)

        #if VX_HAS_BUILTIN(__is_constructible)
            #define VX_DETAIL_TRAITS_IS_CONSTRUCTIBLE(...) __is_constructible(__VA_ARGS__)
        #endif
        #if VX_HAS_BUILTIN(__is_nothrow_constructible)
            #define VX_DETAIL_TRAITS_IS_NOTHROW_CONSTRUCTIBLE(...) __is_nothrow_constructible(__VA_ARGS__)
        #endif
        #if VX_HAS_BUILTIN(__is_assignable)
            #define VX_DETAIL_TRAITS_IS_ASSIGNABLE(T, U) __is_assignable(T, U)
        #endif
        #if VX_HAS_BUILTIN(__is_nothrow_assignable)
            #define VX_DETAIL_TRAITS_IS_NOTHROW_ASSIGNABLE(T, U) __is_nothrow_assignable(T, U)
        #endif
        #if VX_HAS_BUILTIN(__is_destructible)
            #define VX_DETAIL_TRAITS_IS_DESTRUCTIBLE(T) __is_destructible(T)
        #endif
        #if VX_HAS_BUILTIN(__is_nothrow_destructible)
            #define VX_DETAIL_TRAITS_IS_NOTHROW_DESTRUCTIBLE(T) __is_nothrow_destructible(T)
        #endif

        #if VX_HAS_BUILTIN(__is_trivially_destructible)
            #define VX_DETAIL_TRAITS_IS_TRIVIALLY_DESTRUCTIBLE(T) __is_trivially_destructible(T)
        #elif defined(VX_COMPILER_GNUC)
            #define VX_DETAIL_TRAITS_IS_TRIVIALLY_DESTRUCTIBLE(T) \
                (__has_trivial_destructor(T) && is_destructible<T>::value)
        #endif

        #if VX_HAS_BUILTIN(__is_convertible)
            #define VX_DETAIL_TRAITS_IS_CONVERTIBLE(T, U) __is_convertible(T, U)
        #elif defined(VX_COMPILER_CLANG)
            #define VX_DETAIL_TRAITS_IS_CONVERTIBLE(T, U) __is_convertible_to(T, U)
        #endif

        // GCC sometimes lies about the alignment of double on 32-bit unix
        #if !defined(__unix__) || defined(__LP64__)
            #define VX_DETAIL_TRAITS_ALIGNMENT_OF(T) __alignof__(T)
        #endif

    #endif

//=============================================================================
// Newer intrinsics
//=============================================================================

    #if VX_HAS_BUILTIN(__is_nothrow_convertible)
        #define VX_DETAIL_TRAITS_IS_NOTHROW_CONVERTIBLE(T, U) __is_nothrow_convertible(T, U)
    #endif

    #if VX_HAS_BUILTIN(__builtin_is_virtual_base_of)
        #define VX_DETAIL_TRAITS_IS_VIRTUAL_BASE_OF(T, U) __builtin_is_virtual_base_of(T, U)
    #endif

    #if VX_HAS_BUILTIN(__make_integer_seq) || (defined(VX_COMPILER_MSVC) && !defined(VX_COMPILER_CLANG) && (_MSC_VER >= 1910))
        #define VX_DETAIL_TRAITS_HAS_MAKE_INTEGER_SEQ
    #elif defined(VX_COMPILER_GNUC) && !defined(VX_COMPILER_CLANG) && (__GNUC__ >= 8)
        #define VX_DETAIL_TRAITS_HAS_INTEGER_PACK
    #endif

//=============================================================================
// Constant evaluation
//=============================================================================

    #if VX_HAS_BUILTIN(__builtin_is_constant_evaluated) || \
        (defined(VX_COMPILER_GNUC) && (__GNUC__ >= 9)) || \
        (defined(VX_COMPILER_MSVC) && (_MSC_VER >= 1925))
        #define VX_DETAIL_TRAITS_IS_CONSTANT_EVALUATED() __builtin_is_constant_evaluated()
    #endif

#endif // !defined(VX_TRAITS_DISABLE_INTRINSICS)
