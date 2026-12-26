#pragma once

// __builtin_memcpy / memmove / memset / memcmp / memchr exist on every
// GNU-compatible compiler (GCC and Clang), so they share one condition. Unlike
// the C library calls they keep working under -fno-builtin and in freestanding
// builds, and the compiler can fold them (including in constant evaluation).

#if defined(__GNUC__)
    #define VX_DETAIL_MEM_GCC_HAVE_MEMCPY  1
    #define VX_DETAIL_MEM_GCC_HAVE_MEMMOVE 1
    #define VX_DETAIL_MEM_GCC_HAVE_MEMSET  1
    #define VX_DETAIL_MEM_GCC_HAVE_MEMCMP  1
    #define VX_DETAIL_MEM_GCC_HAVE_MEMCHR  1
#endif
