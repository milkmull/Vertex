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
// Trap
//=========================================================================

#if !defined(VX_TRAP_CODE_DEFAULT)
    #define VX_TRAP_CODE_DEFAULT 7 // FAST_FAIL_FATAL_APP_EXIT
#endif

// The code is only meaningful for __fastfail; elsewhere it is ignored.
// (No `::` before builtins: they are not namespace members.)

#if defined(_MSC_VER)
    #define VX_GENERATE_TRAP_CODE(code) __fastfail(static_cast<unsigned int>(code))
#elif VX_HAS_BUILTIN(__builtin_trap) || defined(__GNUC__)
    #define VX_GENERATE_TRAP_CODE(code) (VX_UNUSED(code), __builtin_trap())
#else
    #include <cstdlib>
    #define VX_GENERATE_TRAP_CODE(code) (VX_UNUSED(code), ::std::abort())
#endif

#define VX_GENERATE_TRAP() VX_GENERATE_TRAP_CODE(VX_TRAP_CODE_DEFAULT)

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

//=========================================================================
// Compiler Barrier
//=========================================================================

#if VX_HAS_BUILTIN(__atomic_signal_fence) || (defined(__GNUC__) && (__GNUC__ >= 5))

    #define VX_COMPILER_BARRIER() __atomic_signal_fence(__ATOMIC_SEQ_CST)

#elif defined(_MSC_VER) && (_MSC_VER > 1200) && !defined(__clang__)

    #define VX_COMPILER_BARRIER() _ReadWriteBarrier()

#elif defined(__ibmxl__) || defined(__IBMCPP__)

    #define VX_COMPILER_BARRIER() __fence()

#elif defined(__GNUC__) || (defined(__SUNPRO_CC) && (__SUNPRO_CC >= 0x5120))

    // This is correct for all CPUs when using GCC or Solaris Studio 12.1+
    #define VX_COMPILER_BARRIER() __asm__ __volatile__("" ::: "memory")

#endif

//=========================================================================
// Bit Operations
//=========================================================================

// Native spellings for byte swap, rotate, bit scan and popcount. Each macro is
// defined only if the compiler has that operation, so test with
// #if defined(...), the same convention as the interlocked macros. There are no
// fallbacks here: the code that uses these supplies its own portable version.
//
//   VX_BSWAP16/32/64(x)               byte swap
//   VX_ROTL8/16/32/64(x, r)           rotate left;  r must be in [0, width)
//   VX_ROTR8/16/32/64(x, r)           rotate right; r must be in [0, width)
//   VX_CLZ32/64(x)                    count leading zeros. x must be nonzero
//   VX_CTZ32/64(x)                    count trailing zeros. x must be nonzero
//   VX_BITSCAN_REVERSE32/64(&idx, x)  index of the highest set bit
//   VX_BITSCAN_FORWARD32/64(&idx, x)  index of the lowest set bit
//   VX_POPCOUNT32/64(x)               number of set bits
//
// Operands are unsigned and exactly the width in the name. bswap and rotate
// return the same width; CLZ, CTZ and POPCOUNT return int.
//
// CLZ/CTZ are the GCC/Clang builtins (undefined for zero). VX_BITSCAN_* are the
// MSVC intrinsics: they return nonzero when x != 0 and store the bit index in
// `idx` (an `unsigned long`), and leave `idx` unspecified when x == 0. A
// compiler gets one family or the other, never both.
//
// VX_BIT_INTRINSICS_CONSTEXPR is defined when the macros above can be used in
// constant expressions (GCC/Clang builtins). It is NOT defined for MSVC, whose
// intrinsics cannot be constant-evaluated; VX_BITSCAN_* is never constexpr.
//
// Availability notes:
//  - Rotates: __builtin_rotate* exists only on Clang. GCC has none (it turns
//    the portable shift-or form into a rotate itself), so they are undefined.
//  - 64-bit scans on MSVC exist on x64/ARM64 only; on 32-bit x86 the 64-bit
//    macros are undefined and the caller splits into two 32-bit halves. The
//    same applies to VX_POPCOUNT64.
//  - MSVC popcount is __popcnt, which needs a CPU with POPCNT (x64 CPUs from
//    about 2008 on). It is not defined for ARM64EC. GCC/Clang emit the
//    instruction only when targeting it (-mpopcnt, -march=...); otherwise they
//    call a library routine, which is correct but slower.
//  - Define VX_FORCE_PORTABLE_BITOPS to define none of these, which lets tests
//    compare native against portable results.

#if !defined(VX_FORCE_PORTABLE_BITOPS)

    #if defined(__GNUC__) || defined(__clang__) // includes clang-cl

        #define VX_BIT_INTRINSICS_CONSTEXPR

        #define VX_BSWAP16(x) __builtin_bswap16(x)
        #define VX_BSWAP32(x) __builtin_bswap32(x)
        #define VX_BSWAP64(x) __builtin_bswap64(x)

        #define VX_CLZ32(x) __builtin_clz(x)
        #define VX_CLZ64(x) __builtin_clzll(x)
        #define VX_CTZ32(x) __builtin_ctz(x)
        #define VX_CTZ64(x) __builtin_ctzll(x)

        #define VX_POPCOUNT32(x) __builtin_popcount(x)
        #define VX_POPCOUNT64(x) __builtin_popcountll(x)

        // Clang only
        #if VX_HAS_BUILTIN(__builtin_rotateleft64)

            #define VX_ROTL8(x, r)  __builtin_rotateleft8(x, static_cast<unsigned char>(r))
            #define VX_ROTL16(x, r) __builtin_rotateleft16(x, static_cast<unsigned short>(r))
            #define VX_ROTL32(x, r) __builtin_rotateleft32(x, r)
            #define VX_ROTL64(x, r) __builtin_rotateleft64(x, r)

            #define VX_ROTR8(x, r)  __builtin_rotateright8(x, static_cast<unsigned char>(r))
            #define VX_ROTR16(x, r) __builtin_rotateright16(x, static_cast<unsigned short>(r))
            #define VX_ROTR32(x, r) __builtin_rotateright32(x, r)
            #define VX_ROTR64(x, r) __builtin_rotateright64(x, r)

        #endif

    #elif defined(_MSC_VER)

        #define VX_BSWAP16(x) _byteswap_ushort(x)
        #define VX_BSWAP32(x) static_cast<unsigned int>(_byteswap_ulong(x))
        #define VX_BSWAP64(x) _byteswap_uint64(x)

        #define VX_ROTL8(x, r)  _rotl8(x, static_cast<unsigned char>(r))
        #define VX_ROTL16(x, r) _rotl16(x, static_cast<unsigned char>(r))
        #define VX_ROTL32(x, r) static_cast<unsigned int>(_rotl(x, static_cast<int>(r)))
        #define VX_ROTL64(x, r) static_cast<unsigned long long>(_rotl64(x, static_cast<int>(r)))

        #define VX_ROTR8(x, r)  _rotr8(x, static_cast<unsigned char>(r))
        #define VX_ROTR16(x, r) _rotr16(x, static_cast<unsigned char>(r))
        #define VX_ROTR32(x, r) static_cast<unsigned int>(_rotr(x, static_cast<int>(r)))
        #define VX_ROTR64(x, r) static_cast<unsigned long long>(_rotr64(x, static_cast<int>(r)))

        #define VX_BITSCAN_REVERSE32(idx, x) _BitScanReverse(idx, x)
        #define VX_BITSCAN_FORWARD32(idx, x) _BitScanForward(idx, x)

        #if defined(_M_X64) || defined(_M_ARM64) || defined(_M_ARM64EC)

            #define VX_BITSCAN_REVERSE64(idx, x) _BitScanReverse64(idx, x)
            #define VX_BITSCAN_FORWARD64(idx, x) _BitScanForward64(idx, x)

        #endif

        // ARM64EC defines _M_X64 too, but has no __popcnt.
        #if (defined(_M_X64) || defined(_M_IX86)) && !defined(_M_ARM64EC)

            #define VX_POPCOUNT32(x) static_cast<int>(__popcnt(x))

            #if defined(_M_X64)
                #define VX_POPCOUNT64(x) static_cast<int>(__popcnt64(x))
            #endif

        #endif

    #endif

#endif // !VX_FORCE_PORTABLE_BITOPS
