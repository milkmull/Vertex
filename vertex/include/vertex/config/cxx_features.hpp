#pragma once

#include "vertex/config/feature_detection.hpp"
#include "vertex/config/language.hpp"

#if VX_HAS_INCLUDE(<version>) || VX_CPP_STANDARD >= 20
    #include <version>
#endif

//=========================================================================
// Other Features
//=========================================================================

#if (__cplusplus >= 201103L) || (defined(_MSC_VER) && _MSC_VER >= 1900)
    #define VX_HAVE_NULLPTR_T 1
#else
    #define VX_HAVE_NULLPTR_T 0
#endif

#if defined(__cpp_lib_launder) && __cpp_lib_launder >= 201606L
    #define VX_HAVE_STD_LAUNDER 1
#else
    #define VX_HAVE_STD_LAUNDER 0
#endif

#if defined(__cpp_char8_t) && __cpp_char8_t >= 201811L
    #define VX_HAVE_STD_CHAR8_T 1
#else
    #define VX_HAVE_STD_CHAR8_T 0
#endif

#if defined(__cpp_lib_string_view) && __cpp_lib_string_view >= 201606L
    #define VX_HAVE_STD_STRING_VIEW 1
#else
    #define VX_HAVE_STD_STRING_VIEW 0
#endif

// std::is_invocable / std::is_invocable_r
#if defined(__cpp_lib_is_invocable) && __cpp_lib_is_invocable >= 201703L
    #define VX_HAVE_STD_IS_INVOCABLE 1
#else
    #define VX_HAVE_STD_IS_INVOCABLE 0
#endif

// std::byte
#if defined(__cpp_lib_byte) && __cpp_lib_byte >= 201603L
    #define VX_HAVE_STD_BYTE 1
#else
    #define VX_HAVE_STD_BYTE 0
#endif

// std::is_pointer_interconvertible_base_of
#if defined(__cpp_lib_is_pointer_interconvertible) && \
    __cpp_lib_is_pointer_interconvertible >= 201907L
    #define VX_HAVE_STD_IS_POINTER_INTERCONVERTIBLE 1
#else
    #define VX_HAVE_STD_IS_POINTER_INTERCONVERTIBLE 0
#endif

// std::invoke
#if defined(__cpp_lib_invoke) && __cpp_lib_invoke >= 201411L
    #define VX_HAVE_STD_INVOKE 1
#else
    #define VX_HAVE_STD_INVOKE 0
#endif

//=========================================================================
// Compiler Switches
//=========================================================================

// C++ exceptions (-fno-exceptions, or MSVC without /EHsc)
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)
    #define VX_HAVE_EXCEPTIONS 1
#else
    #define VX_HAVE_EXCEPTIONS 0
#endif

// typeid and dynamic_cast (-fno-rtti, or MSVC /GR-)
#if defined(__cpp_rtti) || defined(__GXX_RTTI) || defined(_CPPRTTI)
    #define VX_HAVE_RTTI 1
#else
    #define VX_HAVE_RTTI 0
#endif
