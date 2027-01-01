#pragma once

#include <limits.h>
#include <stdint.h>

//=============================================================================
// Type sizes
//=============================================================================

#if CHAR_BIT != 8
    #error "vertex/config/type_sizes.hpp: only 8-bit bytes are supported"
#endif

// short

#if defined(__SIZEOF_SHORT__)
    #define VX_SIZEOF_SHORT __SIZEOF_SHORT__
#elif USHRT_MAX == 0xFFU
    #define VX_SIZEOF_SHORT 1
#elif USHRT_MAX == 0xFFFFU
    #define VX_SIZEOF_SHORT 2
#elif USHRT_MAX == 0xFFFFFFFFU
    #define VX_SIZEOF_SHORT 4
#else
    #error "vertex/config/type_sizes.hpp: unsupported sizeof(short)"
#endif

// int

#if defined(__SIZEOF_INT__)
    #define VX_SIZEOF_INT __SIZEOF_INT__
#elif UINT_MAX == 0xFFFFU
    #define VX_SIZEOF_INT 2
#elif UINT_MAX == 0xFFFFFFFFU
    #define VX_SIZEOF_INT 4
#elif UINT_MAX == 0xFFFFFFFFFFFFFFFFU
    #define VX_SIZEOF_INT 8
#else
    #error "vertex/config/type_sizes.hpp: unsupported sizeof(int)"
#endif

// long

#if defined(__SIZEOF_LONG__)
    #define VX_SIZEOF_LONG __SIZEOF_LONG__
#elif ULONG_MAX == 0xFFFFFFFFUL
    #define VX_SIZEOF_LONG 4
#elif ULONG_MAX == 0xFFFFFFFFFFFFFFFFUL
    #define VX_SIZEOF_LONG 8
#else
    #error "vertex/config/type_sizes.hpp: unsupported sizeof(long)"
#endif

// long long

#if defined(__SIZEOF_LONG_LONG__)
    #define VX_SIZEOF_LONG_LONG __SIZEOF_LONG_LONG__
#elif defined(ULLONG_MAX) && (ULLONG_MAX == 0xFFFFFFFFFFFFFFFFULL)
    #define VX_SIZEOF_LONG_LONG 8
#else
    #error "vertex/config/type_sizes.hpp: unsupported sizeof(long long)"
#endif

// pointer

#if defined(__SIZEOF_POINTER__)
    #define VX_SIZEOF_POINTER __SIZEOF_POINTER__
#elif defined(UINTPTR_MAX) && (UINTPTR_MAX == 0xFFFFFFFFU)
    #define VX_SIZEOF_POINTER 4
#elif defined(UINTPTR_MAX) && (UINTPTR_MAX == 0xFFFFFFFFFFFFFFFFU)
    #define VX_SIZEOF_POINTER 8
#else
    #error "vertex/config/type_sizes.hpp: unsupported sizeof(void*)"
#endif
