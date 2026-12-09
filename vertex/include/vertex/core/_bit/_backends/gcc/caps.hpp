#pragma once

#include "vertex/config/macro.hpp"

//=============================================================================
// GCC / Clang bit backend capabilities
//=============================================================================
//
// Also used for clang-cl (the selector routes every clang here). The builtins
// below fold during constant evaluation on both compilers, so this layer needs
// no is_constant_evaluated routing. Availability is derived from compiler
// version and target feature macros; there are no manual override macros.

// __has_builtin exists on Clang and on GCC 10+.
#if defined(__has_builtin)
    #define VX_DETAIL_BIT_GCC_HAS_BUILTIN(x) __has_builtin(x)
#else
    #define VX_DETAIL_BIT_GCC_HAS_BUILTIN(x) 0
#endif

//=========================================================================
// byteswap: __builtin_bswap16 / 32 / 64
//=========================================================================

// GCC 4.8 added bswap16. Clang defines __GNUC__ as 4.2, so test it separately.
#if defined(__clang__) || (__GNUC__ > 4) || (__GNUC__ == 4 && __GNUC_MINOR__ >= 8)
    #define VX_DETAIL_BIT_GCC_HAVE_BYTESWAP 1
#endif

//=========================================================================
// clz / ctz: __builtin_clz / ctz (+ll)
//=========================================================================

// Undefined for 0; the backend only overrides the _nz forms and lets
// generic add the zero test. Available since GCC 3.4. There is no 8/16-bit
// form: widen to unsigned int and adjust (subtract the extra width for clz,
// OR in a sentinel bit for ctz). On targets with no instruction (e.g.
// RISC-V without Zbb, ARMv6-M) the compiler calls into libgcc, which is
// acceptable here.
#define VX_DETAIL_BIT_GCC_HAVE_CLZ_CTZ 1

//=========================================================================
// popcount: __builtin_popcount / __builtin_popcountll
//=========================================================================

// Clang always expands inline (hardware instruction or bit-twiddling).
// GCC emits a call into libgcc's table-based popcount when the target has
// no instruction for it, which is slower than the inline SWAR in generic.
// So on GCC, use it only where a hardware instruction is known to exist:
//   __POPCNT__     x86 with -mpopcnt / -msse4.2 / a suitable -march
//   __aarch64__    NEON CNT is baseline
//   __riscv_zbb    RISC-V Zbb (cpop)
//   __POPCNTD__    POWER7+
#if defined(__clang__) || defined(__POPCNT__) || defined(__aarch64__) || defined(__riscv_zbb) || \
    defined(__POPCNTD__)

    #define VX_DETAIL_BIT_GCC_HAVE_POPCOUNT 1

#endif

//=========================================================================
// rotates: __builtin_rotateleft8/16/32/64 and rotateright
//=========================================================================

// Clang only. GCC has no rotate builtin, but it recognizes the idiom in
// generic and emits the rotate instruction, so nothing is overridden there.
// The builtins rotate by the amount modulo the width.
#if VX_DETAIL_BIT_GCC_HAS_BUILTIN(__builtin_rotateleft32)
    #define VX_DETAIL_BIT_GCC_HAVE_ROTATE 1
#endif

//=========================================================================
// bit_cast: __builtin_bit_cast
//=========================================================================

// constexpr, unlike the memcpy fallback in generic. GCC 11 added it; its
// __has_builtin is not relied on for this one, hence the version test.
#if (defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 11) || \
    VX_DETAIL_BIT_GCC_HAS_BUILTIN(__builtin_bit_cast)

    #define VX_DETAIL_BIT_GCC_HAVE_BUILTIN_BIT_CAST 1

#endif
