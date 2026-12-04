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
// Requires: VX_HAS_BUILTIN / VX_HAS_ATTRIBUTE (feature_detection.hpp),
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

#if (VX_CPP_STANDARD >= 23) && VX_HAS_ATTRIBUTE(assume)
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

//=========================================================================
// Windows Interlocked
//=========================================================================

// Uniformly named wrappers over the MSVC _Interlocked* intrinsics, for the
// atomic module to build on. Everything here is guarded by
// VX_INTERLOCKED_AVAILABLE, which is defined only on real Windows
// (VX_OS_WINDOWS) with an MSVC-style compiler (MSVC or clang-cl). MinGW and
// Cygwin compilers use the GCC/Clang __atomic builtins instead and never get
// these. Testing _MSC_VER alone is not enough: clang can define it under
// -fms-compatibility on non-Windows targets.
//
//   VX_INTERLOCKED_<OP><BITS>(dest, args...)
//   VX_INTERLOCKED_<OP><BITS>_{RELAXED,ACQUIRE,RELEASE}(dest, args...)
//
//   OP:     COMPARE_EXCHANGE(dest, exchange, compare)   returns previous value
//           EXCHANGE(dest, value)                       returns previous value
//           EXCHANGE_ADD(dest, addend)                  returns previous value
//           AND / OR / XOR(dest, mask)                  return previous value
//           BTS / BTR(dest, bit)                        return previous bit
//                                                       (unsigned char)
//   BITS:   8, 16, 32 on every architecture. 64 on x64, ARM and ARM64; x86
//           has only COMPARE_EXCHANGE64. BTS/BTR have no width suffix (32 bit);
//           BTS64/BTR64 exist on x64 only.
//
// The unsuffixed form is a full barrier (seq_cst). The _RELAXED/_ACQUIRE/
// _RELEASE forms exist only on ARM/ARM64, where VX_INTERLOCKED_HAS_ORDER_VARIANTS
// is defined. On x86/x64 every lock-prefixed instruction is already a full
// barrier, so use the unsuffixed form for every order there. acq_rel has no
// variant on any architecture; use the unsuffixed form.
//
// Arguments are cast to the intrinsic's parameter types, so callers may pass
// any integral type of the right width. Test for a specific macro with
// #if defined(...) rather than assuming; each width is either fully provided
// or absent so atomic<> never mixes mechanisms inside one operand size.
//
// Other macros:
//   VX_INTERLOCKED_COMPARE_EXCHANGE128(dest, exchange_hi, exchange_lo, compare)
//       x64 and ARM64 only (ordered forms on ARM64 only). dest must be 16-byte
//       aligned. compare points at two __int64 {low, high}, is overwritten with
//       the previous value, and the macro returns nonzero on success. On x64
//       the CPU must support cmpxchg16b; that is a runtime question this
//       header cannot answer.
//   VX_INTERLOCKED_{COMPARE_EXCHANGE,EXCHANGE,EXCHANGE_ADD}_PTR[_ORDER](...)
//       Pointer-sized versions returning void*. EXCHANGE_ADD_PTR takes a byte
//       offset.

#if defined(VX_OS_WINDOWS) && defined(_MSC_VER)

    // Floor. Everything below (8/16-bit intrinsics, CAS128, ARM _rel
    // exchange) is available from this version on.
    #if _MSC_VER < 1900
        #error "vertex: Windows interlocked support requires MSVC 2015 (_MSC_VER 1900) or newer"
    #endif

    // ARM64EC defines _M_AMD64 as well, so ARM must be tested first. These
    // flags only steer #if logic and are #undef'd at the end of the section.
    #if defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC)
        #define VX_PRIV_IL_ARM
    #elif defined(_M_AMD64) || defined(_M_X64)
        #define VX_PRIV_IL_X64
    #elif defined(_M_IX86)
        #define VX_PRIV_IL_X86
    #else
        #error "vertex: unsupported architecture for MSVC interlocked intrinsics"
    #endif

    #define VX_INTERLOCKED_AVAILABLE

//-----------------------------------------------------------------
// Full barrier (seq_cst), all architectures
//-----------------------------------------------------------------

    #define VX_INTERLOCKED_COMPARE_EXCHANGE8(dest, exchange, compare) \
        _InterlockedCompareExchange8((volatile char*)(dest), (char)(exchange), (char)(compare))

    #define VX_INTERLOCKED_EXCHANGE8(dest, value) \
        _InterlockedExchange8((volatile char*)(dest), (char)(value))

    #define VX_INTERLOCKED_EXCHANGE_ADD8(dest, addend) \
        _InterlockedExchangeAdd8((volatile char*)(dest), (char)(addend))

    #define VX_INTERLOCKED_AND8(dest, mask) \
        _InterlockedAnd8((volatile char*)(dest), (char)(mask))

    #define VX_INTERLOCKED_OR8(dest, mask) \
        _InterlockedOr8((volatile char*)(dest), (char)(mask))

    #define VX_INTERLOCKED_XOR8(dest, mask) \
        _InterlockedXor8((volatile char*)(dest), (char)(mask))

    #define VX_INTERLOCKED_COMPARE_EXCHANGE16(dest, exchange, compare) \
        _InterlockedCompareExchange16((volatile short*)(dest), (short)(exchange), (short)(compare))

    #define VX_INTERLOCKED_EXCHANGE16(dest, value) \
        _InterlockedExchange16((volatile short*)(dest), (short)(value))

    #define VX_INTERLOCKED_EXCHANGE_ADD16(dest, addend) \
        _InterlockedExchangeAdd16((volatile short*)(dest), (short)(addend))

    #define VX_INTERLOCKED_AND16(dest, mask) \
        _InterlockedAnd16((volatile short*)(dest), (short)(mask))

    #define VX_INTERLOCKED_OR16(dest, mask) \
        _InterlockedOr16((volatile short*)(dest), (short)(mask))

    #define VX_INTERLOCKED_XOR16(dest, mask) \
        _InterlockedXor16((volatile short*)(dest), (short)(mask))

    #define VX_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare) \
        _InterlockedCompareExchange((volatile long*)(dest), (long)(exchange), (long)(compare))

    #define VX_INTERLOCKED_EXCHANGE32(dest, value) \
        _InterlockedExchange((volatile long*)(dest), (long)(value))

    #define VX_INTERLOCKED_EXCHANGE_ADD32(dest, addend) \
        _InterlockedExchangeAdd((volatile long*)(dest), (long)(addend))

    #define VX_INTERLOCKED_AND32(dest, mask) \
        _InterlockedAnd((volatile long*)(dest), (long)(mask))

    #define VX_INTERLOCKED_OR32(dest, mask) \
        _InterlockedOr((volatile long*)(dest), (long)(mask))

    #define VX_INTERLOCKED_XOR32(dest, mask) \
        _InterlockedXor((volatile long*)(dest), (long)(mask))

    #define VX_INTERLOCKED_BTS(dest, bit) \
        _interlockedbittestandset((volatile long*)(dest), (long)(bit))
    #define VX_INTERLOCKED_BTR(dest, bit) \
        _interlockedbittestandreset((volatile long*)(dest), (long)(bit))

    // CAS64 exists everywhere (cmpxchg8b on x86; every MSVC x86 target has it).
    #define VX_INTERLOCKED_COMPARE_EXCHANGE64(dest, exchange, compare) \
        _InterlockedCompareExchange64((volatile __int64*)(dest), (__int64)(exchange), (__int64)(compare))

    // The rest of the 64 bit set is not available on 32 bit x86.
    #if !defined(VX_PRIV_IL_X86)

        #define VX_INTERLOCKED_EXCHANGE64(dest, value) \
            _InterlockedExchange64((volatile __int64*)(dest), (__int64)(value))

        #define VX_INTERLOCKED_EXCHANGE_ADD64(dest, addend) \
            _InterlockedExchangeAdd64((volatile __int64*)(dest), (__int64)(addend))

        #define VX_INTERLOCKED_AND64(dest, mask) \
            _InterlockedAnd64((volatile __int64*)(dest), (__int64)(mask))

        #define VX_INTERLOCKED_OR64(dest, mask) \
            _InterlockedOr64((volatile __int64*)(dest), (__int64)(mask))

        #define VX_INTERLOCKED_XOR64(dest, mask) \
            _InterlockedXor64((volatile __int64*)(dest), (__int64)(mask))

    #endif

    // x64 only (not ARM64EC, which is why this tests the arch flag).
    #if defined(VX_PRIV_IL_X64)

        #define VX_INTERLOCKED_BTS64(dest, bit) \
            _interlockedbittestandset64((volatile __int64*)(dest), (__int64)(bit))
        #define VX_INTERLOCKED_BTR64(dest, bit) \
            _interlockedbittestandreset64((volatile __int64*)(dest), (__int64)(bit))

    #endif

    #if defined(VX_PRIV_IL_X64) || defined(_M_ARM64) || defined(_M_ARM64EC)

        #define VX_INTERLOCKED_COMPARE_EXCHANGE128(dest, exchange_hi, exchange_lo, compare) \
            _InterlockedCompareExchange128((volatile __int64*)(dest), (__int64)(exchange_hi), (__int64)(exchange_lo), (__int64*)(compare))

    #endif

//-----------------------------------------------------------------
// Weak orders (ARM and ARM64 only)
//-----------------------------------------------------------------

    #if defined(VX_PRIV_IL_ARM)

        #define VX_INTERLOCKED_HAS_ORDER_VARIANTS

        #define VX_INTERLOCKED_COMPARE_EXCHANGE8_RELAXED(dest, exchange, compare) \
            _InterlockedCompareExchange8_nf((volatile char*)(dest), (char)(exchange), (char)(compare))
        #define VX_INTERLOCKED_COMPARE_EXCHANGE8_ACQUIRE(dest, exchange, compare) \
            _InterlockedCompareExchange8_acq((volatile char*)(dest), (char)(exchange), (char)(compare))
        #define VX_INTERLOCKED_COMPARE_EXCHANGE8_RELEASE(dest, exchange, compare) \
            _InterlockedCompareExchange8_rel((volatile char*)(dest), (char)(exchange), (char)(compare))

        #define VX_INTERLOCKED_EXCHANGE8_RELAXED(dest, value) \
            _InterlockedExchange8_nf((volatile char*)(dest), (char)(value))
        #define VX_INTERLOCKED_EXCHANGE8_ACQUIRE(dest, value) \
            _InterlockedExchange8_acq((volatile char*)(dest), (char)(value))
        #define VX_INTERLOCKED_EXCHANGE8_RELEASE(dest, value) \
            _InterlockedExchange8_rel((volatile char*)(dest), (char)(value))

        #define VX_INTERLOCKED_EXCHANGE_ADD8_RELAXED(dest, addend) \
            _InterlockedExchangeAdd8_nf((volatile char*)(dest), (char)(addend))
        #define VX_INTERLOCKED_EXCHANGE_ADD8_ACQUIRE(dest, addend) \
            _InterlockedExchangeAdd8_acq((volatile char*)(dest), (char)(addend))
        #define VX_INTERLOCKED_EXCHANGE_ADD8_RELEASE(dest, addend) \
            _InterlockedExchangeAdd8_rel((volatile char*)(dest), (char)(addend))

        #define VX_INTERLOCKED_AND8_RELAXED(dest, mask) \
            _InterlockedAnd8_nf((volatile char*)(dest), (char)(mask))
        #define VX_INTERLOCKED_AND8_ACQUIRE(dest, mask) \
            _InterlockedAnd8_acq((volatile char*)(dest), (char)(mask))
        #define VX_INTERLOCKED_AND8_RELEASE(dest, mask) \
            _InterlockedAnd8_rel((volatile char*)(dest), (char)(mask))

        #define VX_INTERLOCKED_OR8_RELAXED(dest, mask) \
            _InterlockedOr8_nf((volatile char*)(dest), (char)(mask))
        #define VX_INTERLOCKED_OR8_ACQUIRE(dest, mask) \
            _InterlockedOr8_acq((volatile char*)(dest), (char)(mask))
        #define VX_INTERLOCKED_OR8_RELEASE(dest, mask) \
            _InterlockedOr8_rel((volatile char*)(dest), (char)(mask))

        #define VX_INTERLOCKED_XOR8_RELAXED(dest, mask) \
            _InterlockedXor8_nf((volatile char*)(dest), (char)(mask))
        #define VX_INTERLOCKED_XOR8_ACQUIRE(dest, mask) \
            _InterlockedXor8_acq((volatile char*)(dest), (char)(mask))
        #define VX_INTERLOCKED_XOR8_RELEASE(dest, mask) \
            _InterlockedXor8_rel((volatile char*)(dest), (char)(mask))

        #define VX_INTERLOCKED_COMPARE_EXCHANGE16_RELAXED(dest, exchange, compare) \
            _InterlockedCompareExchange16_nf((volatile short*)(dest), (short)(exchange), (short)(compare))
        #define VX_INTERLOCKED_COMPARE_EXCHANGE16_ACQUIRE(dest, exchange, compare) \
            _InterlockedCompareExchange16_acq((volatile short*)(dest), (short)(exchange), (short)(compare))
        #define VX_INTERLOCKED_COMPARE_EXCHANGE16_RELEASE(dest, exchange, compare) \
            _InterlockedCompareExchange16_rel((volatile short*)(dest), (short)(exchange), (short)(compare))

        #define VX_INTERLOCKED_EXCHANGE16_RELAXED(dest, value) \
            _InterlockedExchange16_nf((volatile short*)(dest), (short)(value))
        #define VX_INTERLOCKED_EXCHANGE16_ACQUIRE(dest, value) \
            _InterlockedExchange16_acq((volatile short*)(dest), (short)(value))
        #define VX_INTERLOCKED_EXCHANGE16_RELEASE(dest, value) \
            _InterlockedExchange16_rel((volatile short*)(dest), (short)(value))

        #define VX_INTERLOCKED_EXCHANGE_ADD16_RELAXED(dest, addend) \
            _InterlockedExchangeAdd16_nf((volatile short*)(dest), (short)(addend))
        #define VX_INTERLOCKED_EXCHANGE_ADD16_ACQUIRE(dest, addend) \
            _InterlockedExchangeAdd16_acq((volatile short*)(dest), (short)(addend))
        #define VX_INTERLOCKED_EXCHANGE_ADD16_RELEASE(dest, addend) \
            _InterlockedExchangeAdd16_rel((volatile short*)(dest), (short)(addend))

        #define VX_INTERLOCKED_AND16_RELAXED(dest, mask) \
            _InterlockedAnd16_nf((volatile short*)(dest), (short)(mask))
        #define VX_INTERLOCKED_AND16_ACQUIRE(dest, mask) \
            _InterlockedAnd16_acq((volatile short*)(dest), (short)(mask))
        #define VX_INTERLOCKED_AND16_RELEASE(dest, mask) \
            _InterlockedAnd16_rel((volatile short*)(dest), (short)(mask))

        #define VX_INTERLOCKED_OR16_RELAXED(dest, mask) \
            _InterlockedOr16_nf((volatile short*)(dest), (short)(mask))
        #define VX_INTERLOCKED_OR16_ACQUIRE(dest, mask) \
            _InterlockedOr16_acq((volatile short*)(dest), (short)(mask))
        #define VX_INTERLOCKED_OR16_RELEASE(dest, mask) \
            _InterlockedOr16_rel((volatile short*)(dest), (short)(mask))

        #define VX_INTERLOCKED_XOR16_RELAXED(dest, mask) \
            _InterlockedXor16_nf((volatile short*)(dest), (short)(mask))
        #define VX_INTERLOCKED_XOR16_ACQUIRE(dest, mask) \
            _InterlockedXor16_acq((volatile short*)(dest), (short)(mask))
        #define VX_INTERLOCKED_XOR16_RELEASE(dest, mask) \
            _InterlockedXor16_rel((volatile short*)(dest), (short)(mask))

        #define VX_INTERLOCKED_COMPARE_EXCHANGE32_RELAXED(dest, exchange, compare) \
            _InterlockedCompareExchange_nf((volatile long*)(dest), (long)(exchange), (long)(compare))
        #define VX_INTERLOCKED_COMPARE_EXCHANGE32_ACQUIRE(dest, exchange, compare) \
            _InterlockedCompareExchange_acq((volatile long*)(dest), (long)(exchange), (long)(compare))
        #define VX_INTERLOCKED_COMPARE_EXCHANGE32_RELEASE(dest, exchange, compare) \
            _InterlockedCompareExchange_rel((volatile long*)(dest), (long)(exchange), (long)(compare))

        #define VX_INTERLOCKED_EXCHANGE32_RELAXED(dest, value) \
            _InterlockedExchange_nf((volatile long*)(dest), (long)(value))
        #define VX_INTERLOCKED_EXCHANGE32_ACQUIRE(dest, value) \
            _InterlockedExchange_acq((volatile long*)(dest), (long)(value))
        #define VX_INTERLOCKED_EXCHANGE32_RELEASE(dest, value) \
            _InterlockedExchange_rel((volatile long*)(dest), (long)(value))

        #define VX_INTERLOCKED_EXCHANGE_ADD32_RELAXED(dest, addend) \
            _InterlockedExchangeAdd_nf((volatile long*)(dest), (long)(addend))
        #define VX_INTERLOCKED_EXCHANGE_ADD32_ACQUIRE(dest, addend) \
            _InterlockedExchangeAdd_acq((volatile long*)(dest), (long)(addend))
        #define VX_INTERLOCKED_EXCHANGE_ADD32_RELEASE(dest, addend) \
            _InterlockedExchangeAdd_rel((volatile long*)(dest), (long)(addend))

        #define VX_INTERLOCKED_AND32_RELAXED(dest, mask) \
            _InterlockedAnd_nf((volatile long*)(dest), (long)(mask))
        #define VX_INTERLOCKED_AND32_ACQUIRE(dest, mask) \
            _InterlockedAnd_acq((volatile long*)(dest), (long)(mask))
        #define VX_INTERLOCKED_AND32_RELEASE(dest, mask) \
            _InterlockedAnd_rel((volatile long*)(dest), (long)(mask))

        #define VX_INTERLOCKED_OR32_RELAXED(dest, mask) \
            _InterlockedOr_nf((volatile long*)(dest), (long)(mask))
        #define VX_INTERLOCKED_OR32_ACQUIRE(dest, mask) \
            _InterlockedOr_acq((volatile long*)(dest), (long)(mask))
        #define VX_INTERLOCKED_OR32_RELEASE(dest, mask) \
            _InterlockedOr_rel((volatile long*)(dest), (long)(mask))

        #define VX_INTERLOCKED_XOR32_RELAXED(dest, mask) \
            _InterlockedXor_nf((volatile long*)(dest), (long)(mask))
        #define VX_INTERLOCKED_XOR32_ACQUIRE(dest, mask) \
            _InterlockedXor_acq((volatile long*)(dest), (long)(mask))
        #define VX_INTERLOCKED_XOR32_RELEASE(dest, mask) \
            _InterlockedXor_rel((volatile long*)(dest), (long)(mask))

        #define VX_INTERLOCKED_COMPARE_EXCHANGE64_RELAXED(dest, exchange, compare) \
            _InterlockedCompareExchange64_nf((volatile __int64*)(dest), (__int64)(exchange), (__int64)(compare))
        #define VX_INTERLOCKED_COMPARE_EXCHANGE64_ACQUIRE(dest, exchange, compare) \
            _InterlockedCompareExchange64_acq((volatile __int64*)(dest), (__int64)(exchange), (__int64)(compare))
        #define VX_INTERLOCKED_COMPARE_EXCHANGE64_RELEASE(dest, exchange, compare) \
            _InterlockedCompareExchange64_rel((volatile __int64*)(dest), (__int64)(exchange), (__int64)(compare))

        #define VX_INTERLOCKED_EXCHANGE64_RELAXED(dest, value) \
            _InterlockedExchange64_nf((volatile __int64*)(dest), (__int64)(value))
        #define VX_INTERLOCKED_EXCHANGE64_ACQUIRE(dest, value) \
            _InterlockedExchange64_acq((volatile __int64*)(dest), (__int64)(value))
        #define VX_INTERLOCKED_EXCHANGE64_RELEASE(dest, value) \
            _InterlockedExchange64_rel((volatile __int64*)(dest), (__int64)(value))

        #define VX_INTERLOCKED_EXCHANGE_ADD64_RELAXED(dest, addend) \
            _InterlockedExchangeAdd64_nf((volatile __int64*)(dest), (__int64)(addend))
        #define VX_INTERLOCKED_EXCHANGE_ADD64_ACQUIRE(dest, addend) \
            _InterlockedExchangeAdd64_acq((volatile __int64*)(dest), (__int64)(addend))
        #define VX_INTERLOCKED_EXCHANGE_ADD64_RELEASE(dest, addend) \
            _InterlockedExchangeAdd64_rel((volatile __int64*)(dest), (__int64)(addend))

        #define VX_INTERLOCKED_AND64_RELAXED(dest, mask) \
            _InterlockedAnd64_nf((volatile __int64*)(dest), (__int64)(mask))
        #define VX_INTERLOCKED_AND64_ACQUIRE(dest, mask) \
            _InterlockedAnd64_acq((volatile __int64*)(dest), (__int64)(mask))
        #define VX_INTERLOCKED_AND64_RELEASE(dest, mask) \
            _InterlockedAnd64_rel((volatile __int64*)(dest), (__int64)(mask))

        #define VX_INTERLOCKED_OR64_RELAXED(dest, mask) \
            _InterlockedOr64_nf((volatile __int64*)(dest), (__int64)(mask))
        #define VX_INTERLOCKED_OR64_ACQUIRE(dest, mask) \
            _InterlockedOr64_acq((volatile __int64*)(dest), (__int64)(mask))
        #define VX_INTERLOCKED_OR64_RELEASE(dest, mask) \
            _InterlockedOr64_rel((volatile __int64*)(dest), (__int64)(mask))

        #define VX_INTERLOCKED_XOR64_RELAXED(dest, mask) \
            _InterlockedXor64_nf((volatile __int64*)(dest), (__int64)(mask))
        #define VX_INTERLOCKED_XOR64_ACQUIRE(dest, mask) \
            _InterlockedXor64_acq((volatile __int64*)(dest), (__int64)(mask))
        #define VX_INTERLOCKED_XOR64_RELEASE(dest, mask) \
            _InterlockedXor64_rel((volatile __int64*)(dest), (__int64)(mask))

        #define VX_INTERLOCKED_BTS_RELAXED(dest, bit) \
            _interlockedbittestandset_nf((volatile long*)(dest), (long)(bit))
        #define VX_INTERLOCKED_BTS_ACQUIRE(dest, bit) \
            _interlockedbittestandset_acq((volatile long*)(dest), (long)(bit))
        #define VX_INTERLOCKED_BTS_RELEASE(dest, bit) \
            _interlockedbittestandset_rel((volatile long*)(dest), (long)(bit))

        #define VX_INTERLOCKED_BTR_RELAXED(dest, bit) \
            _interlockedbittestandreset_nf((volatile long*)(dest), (long)(bit))
        #define VX_INTERLOCKED_BTR_ACQUIRE(dest, bit) \
            _interlockedbittestandreset_acq((volatile long*)(dest), (long)(bit))
        #define VX_INTERLOCKED_BTR_RELEASE(dest, bit) \
            _interlockedbittestandreset_rel((volatile long*)(dest), (long)(bit))

        #if defined(_M_ARM64) || defined(_M_ARM64EC)

            #define VX_INTERLOCKED_COMPARE_EXCHANGE128_RELAXED(dest, exchange_hi, exchange_lo, compare) \
                _InterlockedCompareExchange128_nf((volatile __int64*)(dest), (__int64)(exchange_hi), (__int64)(exchange_lo), (__int64*)(compare))
            #define VX_INTERLOCKED_COMPARE_EXCHANGE128_ACQUIRE(dest, exchange_hi, exchange_lo, compare) \
                _InterlockedCompareExchange128_acq((volatile __int64*)(dest), (__int64)(exchange_hi), (__int64)(exchange_lo), (__int64*)(compare))
            #define VX_INTERLOCKED_COMPARE_EXCHANGE128_RELEASE(dest, exchange_hi, exchange_lo, compare) \
                _InterlockedCompareExchange128_rel((volatile __int64*)(dest), (__int64)(exchange_hi), (__int64)(exchange_lo), (__int64*)(compare))

        #endif

    #endif // VX_PRIV_IL_ARM

    //-----------------------------------------------------------------
    // Pointer sized
    //-----------------------------------------------------------------

    // Built on the integer versions instead of the *Pointer intrinsics, which
    // are macros over the 32 bit ones on x86 anyway.
    #if defined(_WIN64)

        #define VX_INTERLOCKED_COMPARE_EXCHANGE_PTR(dest, exchange, compare) \
            ((void*)VX_INTERLOCKED_COMPARE_EXCHANGE64(dest, exchange, compare))
        #define VX_INTERLOCKED_EXCHANGE_PTR(dest, value) \
            ((void*)VX_INTERLOCKED_EXCHANGE64(dest, value))
        #define VX_INTERLOCKED_EXCHANGE_ADD_PTR(dest, byte_offset) \
            ((void*)VX_INTERLOCKED_EXCHANGE_ADD64(dest, byte_offset))

        #if defined(VX_INTERLOCKED_HAS_ORDER_VARIANTS)

            #define VX_INTERLOCKED_COMPARE_EXCHANGE_PTR_RELAXED(dest, exchange, compare) \
                ((void*)VX_INTERLOCKED_COMPARE_EXCHANGE64_RELAXED(dest, exchange, compare))
            #define VX_INTERLOCKED_EXCHANGE_PTR_RELAXED(dest, value) \
                ((void*)VX_INTERLOCKED_EXCHANGE64_RELAXED(dest, value))
            #define VX_INTERLOCKED_EXCHANGE_ADD_PTR_RELAXED(dest, byte_offset) \
                ((void*)VX_INTERLOCKED_EXCHANGE_ADD64_RELAXED(dest, byte_offset))
            #define VX_INTERLOCKED_COMPARE_EXCHANGE_PTR_ACQUIRE(dest, exchange, compare) \
                ((void*)VX_INTERLOCKED_COMPARE_EXCHANGE64_ACQUIRE(dest, exchange, compare))
            #define VX_INTERLOCKED_EXCHANGE_PTR_ACQUIRE(dest, value) \
                ((void*)VX_INTERLOCKED_EXCHANGE64_ACQUIRE(dest, value))
            #define VX_INTERLOCKED_EXCHANGE_ADD_PTR_ACQUIRE(dest, byte_offset) \
                ((void*)VX_INTERLOCKED_EXCHANGE_ADD64_ACQUIRE(dest, byte_offset))
            #define VX_INTERLOCKED_COMPARE_EXCHANGE_PTR_RELEASE(dest, exchange, compare) \
                ((void*)VX_INTERLOCKED_COMPARE_EXCHANGE64_RELEASE(dest, exchange, compare))
            #define VX_INTERLOCKED_EXCHANGE_PTR_RELEASE(dest, value) \
                ((void*)VX_INTERLOCKED_EXCHANGE64_RELEASE(dest, value))
            #define VX_INTERLOCKED_EXCHANGE_ADD_PTR_RELEASE(dest, byte_offset) \
                ((void*)VX_INTERLOCKED_EXCHANGE_ADD64_RELEASE(dest, byte_offset))

        #endif

    #else

        #define VX_INTERLOCKED_COMPARE_EXCHANGE_PTR(dest, exchange, compare) \
            ((void*)VX_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare))
        #define VX_INTERLOCKED_EXCHANGE_PTR(dest, value) \
            ((void*)VX_INTERLOCKED_EXCHANGE32(dest, value))
        #define VX_INTERLOCKED_EXCHANGE_ADD_PTR(dest, byte_offset) \
            ((void*)VX_INTERLOCKED_EXCHANGE_ADD32(dest, byte_offset))

        #if defined(VX_INTERLOCKED_HAS_ORDER_VARIANTS)

            #define VX_INTERLOCKED_COMPARE_EXCHANGE_PTR_RELAXED(dest, exchange, compare) \
                ((void*)VX_INTERLOCKED_COMPARE_EXCHANGE32_RELAXED(dest, exchange, compare))
            #define VX_INTERLOCKED_EXCHANGE_PTR_RELAXED(dest, value) \
                ((void*)VX_INTERLOCKED_EXCHANGE32_RELAXED(dest, value))
            #define VX_INTERLOCKED_EXCHANGE_ADD_PTR_RELAXED(dest, byte_offset) \
                ((void*)VX_INTERLOCKED_EXCHANGE_ADD32_RELAXED(dest, byte_offset))
            #define VX_INTERLOCKED_COMPARE_EXCHANGE_PTR_ACQUIRE(dest, exchange, compare) \
                ((void*)VX_INTERLOCKED_COMPARE_EXCHANGE32_ACQUIRE(dest, exchange, compare))
            #define VX_INTERLOCKED_EXCHANGE_PTR_ACQUIRE(dest, value) \
                ((void*)VX_INTERLOCKED_EXCHANGE32_ACQUIRE(dest, value))
            #define VX_INTERLOCKED_EXCHANGE_ADD_PTR_ACQUIRE(dest, byte_offset) \
                ((void*)VX_INTERLOCKED_EXCHANGE_ADD32_ACQUIRE(dest, byte_offset))
            #define VX_INTERLOCKED_COMPARE_EXCHANGE_PTR_RELEASE(dest, exchange, compare) \
                ((void*)VX_INTERLOCKED_COMPARE_EXCHANGE32_RELEASE(dest, exchange, compare))
            #define VX_INTERLOCKED_EXCHANGE_PTR_RELEASE(dest, value) \
                ((void*)VX_INTERLOCKED_EXCHANGE32_RELEASE(dest, value))
            #define VX_INTERLOCKED_EXCHANGE_ADD_PTR_RELEASE(dest, byte_offset) \
                ((void*)VX_INTERLOCKED_EXCHANGE_ADD32_RELEASE(dest, byte_offset))

        #endif

    #endif

    #undef VX_PRIV_IL_ARM
    #undef VX_PRIV_IL_X64
    #undef VX_PRIV_IL_X86

#endif // VX_OS_WINDOWS && _MSC_VER

//=========================================================================
// GCC/Clang Atomic Builtins
//=========================================================================

// Uniformly named wrappers over the GCC/Clang __atomic_* builtins (the C++11
// memory model) and, as a fallback for old compilers, the legacy __sync_*
// builtins. Like the interlocked section, these are building blocks for the
// atomic module and contain no policy. Both families are guarded by an
// availability macro; test it, do not assume.
//
//   VX_ATOMIC_BUILTINS_AVAILABLE   the __atomic_* family exists
//   VX_SYNC_BUILTINS_AVAILABLE     the __sync_* family exists
//
// Both can be defined at once (any modern GCC/Clang), and on clang-cl both of
// these AND the Windows interlocked macros are defined. This header does not
// pick between mechanisms; the atomic module must choose ONE per operand size
// (suggested priority: __atomic, then interlocked, then __sync) so that
// atomic<> never mixes mechanisms inside one operand size.
//
// ---------------------------------------------------------------------------
// __atomic family
// ---------------------------------------------------------------------------
//
// Memory orders (plain integers, passed as the `order` argument):
//   VX_ATOMIC_ORDER_RELAXED / CONSUME / ACQUIRE / RELEASE / ACQ_REL / SEQ_CST
// CONSUME is promoted to ACQUIRE by every current compiler. Do not rely on it.
//
// Order restrictions (violating them is UB or a compiler diagnostic):
//   LOAD     : RELAXED, CONSUME, ACQUIRE, SEQ_CST
//   STORE    : RELAXED, RELEASE, SEQ_CST
//   CAS fail : RELAXED, CONSUME, ACQUIRE, SEQ_CST, and (before C++17 rules were
//              adopted by GCC 9) not stronger than the success order
//
//   VX_ATOMIC_LOAD(ptr, order)                         returns value
//   VX_ATOMIC_STORE(ptr, value, order)
//   VX_ATOMIC_EXCHANGE(ptr, value, order)              returns previous value
//   VX_ATOMIC_COMPARE_EXCHANGE_STRONG(ptr, expected_ptr, desired, success, failure)
//   VX_ATOMIC_COMPARE_EXCHANGE_WEAK  (ptr, expected_ptr, desired, success, failure)
//       expected_ptr is a POINTER to the expected value; on failure it is
//       overwritten with the current value. Returns bool (true = exchanged).
//       WEAK may fail spuriously: use in a loop. Note the argument order
//       differs from VX_INTERLOCKED_COMPARE_EXCHANGE*(dest, exchange, compare).
//
//   VX_ATOMIC_FETCH_{ADD,SUB,AND,OR,XOR,NAND}(ptr, value, order)
//       return the PREVIOUS value
//   VX_ATOMIC_{ADD,SUB,AND,OR,XOR,NAND}_FETCH(ptr, value, order)
//       return the NEW value
//   NAND computes ~(old & value).
//   Pointer operands are NOT scaled: fetch_add on a T* adds a byte offset.
//   The atomic module must multiply by sizeof(T) itself.
//
//   VX_ATOMIC_FETCH_{MIN,MAX}(ptr, value, order)       defined only if available
//       (Clang only; GCC has no such builtins)
//
//   VX_ATOMIC_TEST_AND_SET(ptr, order)                 bool/char flag; returns
//                                                      previous state (bool)
//   VX_ATOMIC_CLEAR(ptr, order)                        order: RELAXED, RELEASE,
//                                                      SEQ_CST
//
//   VX_ATOMIC_THREAD_FENCE(order)                      inter-thread fence
//   VX_ATOMIC_SIGNAL_FENCE(order)                      compiler-only fence
//                                                      (thread vs. signal
//                                                      handler on same thread)
//
//   VX_ATOMIC_ALWAYS_LOCK_FREE(size)                   constant expression
//   VX_ATOMIC_IS_LOCK_FREE(size, ptr)                  may be a runtime query;
//                                                      ptr may be nullptr to
//                                                      mean "typically aligned"
//
// Generic forms, which take pointers to value storage instead of by-value
// arguments and so work for any trivially copyable type of size 1, 2, 4, 8, 16
// (other sizes fall through to libatomic and may take a lock):
//
//   VX_ATOMIC_LOAD_GENERIC(ptr, ret_ptr, order)
//   VX_ATOMIC_STORE_GENERIC(ptr, val_ptr, order)
//   VX_ATOMIC_EXCHANGE_GENERIC(ptr, val_ptr, ret_ptr, order)
//   VX_ATOMIC_COMPARE_EXCHANGE_GENERIC(ptr, expected_ptr, desired_ptr, weak,
//                                      success, failure)
//
// Notes:
//  - The _n builtins take an operand of size 1, 2, 4, 8 or 16 bytes and return
//    the type of *ptr. Misaligned operands are UB.
//  - 64-bit operands on 32-bit targets, and 16-byte operands everywhere, may
//    not be lock-free. On x86-64 the 16-byte forms need -mcx16 to be inlined
//    (GCC otherwise calls libatomic, which may need -latomic; Clang emits a
//    libcall). Query VX_ATOMIC_ALWAYS_LOCK_FREE rather than assuming.
//  - Every builtin here is a full compiler barrier for the given order, and
//    emits the CPU fences the order requires. Contrast VX_COMPILER_BARRIER.

#if defined(__clang__)
    // Clang reports itself as GCC 4.2, so it must be tested first.
    #if VX_HAS_BUILTIN(__atomic_load_n)
        #define VX_ATOMIC_BUILTINS_AVAILABLE
    #endif
#elif defined(__GNUC__)
    // __atomic_* arrived in GCC 4.7. __has_builtin does not exist before GCC 10,
    // so test the version.
    #if (__GNUC__ > 4) || (__GNUC__ == 4 && __GNUC_MINOR__ >= 7)
        #define VX_ATOMIC_BUILTINS_AVAILABLE
    #endif
#endif

#if defined(VX_ATOMIC_BUILTINS_AVAILABLE)

    #define VX_ATOMIC_ORDER_RELAXED __ATOMIC_RELAXED
    #define VX_ATOMIC_ORDER_CONSUME __ATOMIC_CONSUME
    #define VX_ATOMIC_ORDER_ACQUIRE __ATOMIC_ACQUIRE
    #define VX_ATOMIC_ORDER_RELEASE __ATOMIC_RELEASE
    #define VX_ATOMIC_ORDER_ACQ_REL __ATOMIC_ACQ_REL
    #define VX_ATOMIC_ORDER_SEQ_CST __ATOMIC_SEQ_CST

    #define VX_ATOMIC_LOAD(ptr, order)            __atomic_load_n(ptr, order)
    #define VX_ATOMIC_STORE(ptr, value, order)    __atomic_store_n(ptr, value, order)
    #define VX_ATOMIC_EXCHANGE(ptr, value, order) __atomic_exchange_n(ptr, value, order)

    #define VX_ATOMIC_COMPARE_EXCHANGE_STRONG(ptr, expected, desired, success, failure) \
        __atomic_compare_exchange_n(ptr, expected, desired, false, success, failure)
    #define VX_ATOMIC_COMPARE_EXCHANGE_WEAK(ptr, expected, desired, success, failure) \
        __atomic_compare_exchange_n(ptr, expected, desired, true, success, failure)

    // Returns the previous value
    #define VX_ATOMIC_FETCH_ADD(ptr, value, order)  __atomic_fetch_add(ptr, value, order)
    #define VX_ATOMIC_FETCH_SUB(ptr, value, order)  __atomic_fetch_sub(ptr, value, order)
    #define VX_ATOMIC_FETCH_AND(ptr, value, order)  __atomic_fetch_and(ptr, value, order)
    #define VX_ATOMIC_FETCH_OR(ptr, value, order)   __atomic_fetch_or(ptr, value, order)
    #define VX_ATOMIC_FETCH_XOR(ptr, value, order)  __atomic_fetch_xor(ptr, value, order)
    #define VX_ATOMIC_FETCH_NAND(ptr, value, order) __atomic_fetch_nand(ptr, value, order)

    // Returns the new value
    #define VX_ATOMIC_ADD_FETCH(ptr, value, order)  __atomic_add_fetch(ptr, value, order)
    #define VX_ATOMIC_SUB_FETCH(ptr, value, order)  __atomic_sub_fetch(ptr, value, order)
    #define VX_ATOMIC_AND_FETCH(ptr, value, order)  __atomic_and_fetch(ptr, value, order)
    #define VX_ATOMIC_OR_FETCH(ptr, value, order)   __atomic_or_fetch(ptr, value, order)
    #define VX_ATOMIC_XOR_FETCH(ptr, value, order)  __atomic_xor_fetch(ptr, value, order)
    #define VX_ATOMIC_NAND_FETCH(ptr, value, order) __atomic_nand_fetch(ptr, value, order)

    // Clang only. Probed individually because availability varies by version.
    #if defined(__clang__) && VX_HAS_BUILTIN(__atomic_fetch_min) && VX_HAS_BUILTIN(__atomic_fetch_max)
        #define VX_ATOMIC_FETCH_MIN(ptr, value, order) __atomic_fetch_min(ptr, value, order)
        #define VX_ATOMIC_FETCH_MAX(ptr, value, order) __atomic_fetch_max(ptr, value, order)
    #endif

    #define VX_ATOMIC_TEST_AND_SET(ptr, order) __atomic_test_and_set(ptr, order)
    #define VX_ATOMIC_CLEAR(ptr, order)        __atomic_clear(ptr, order)

    #define VX_ATOMIC_THREAD_FENCE(order) __atomic_thread_fence(order)
    #define VX_ATOMIC_SIGNAL_FENCE(order) __atomic_signal_fence(order)

    // Size in bytes. Passing 0 as the pointer means "typical alignment for the size".
    #define VX_ATOMIC_ALWAYS_LOCK_FREE(size)  __atomic_always_lock_free(size, 0)
    #define VX_ATOMIC_IS_LOCK_FREE(size, ptr) __atomic_is_lock_free(size, ptr)

    // Generic (pointer-to-value) forms
    #define VX_ATOMIC_LOAD_GENERIC(ptr, ret, order) \
        __atomic_load(ptr, ret, order)
    #define VX_ATOMIC_STORE_GENERIC(ptr, val, order) \
        __atomic_store(ptr, val, order)
    #define VX_ATOMIC_EXCHANGE_GENERIC(ptr, val, ret, order) \
        __atomic_exchange(ptr, val, ret, order)
    #define VX_ATOMIC_COMPARE_EXCHANGE_GENERIC(ptr, expected, desired, weak, success, failure) \
        __atomic_compare_exchange(ptr, expected, desired, weak, success, failure)

#endif // VX_ATOMIC_BUILTINS_AVAILABLE

// ---------------------------------------------------------------------------
// __sync family (legacy)
// ---------------------------------------------------------------------------
//
// Pre-C++11 GCC builtins, still the only option on GCC 4.1 to 4.6. Prefer
// __atomic wherever VX_ATOMIC_BUILTINS_AVAILABLE is defined. Differences that
// matter:
//   - Every operation is a FULL barrier except the two lock operations below.
//     There are no order arguments.
//   - There is no load or store. Do not emulate a load with fetch_add(p, 0)
//     (it is a write and dirties the cache line); use a volatile read between
//     VX_SYNC_SYNCHRONIZE() calls, or CAS(p, 0, 0) if a true RMW is acceptable.
//   - NAND changed meaning in GCC 4.4: it computes ~(old & value) from then on
//     and (old & ~value) before. This header requires 4.4+ semantics.
//
//   VX_SYNC_FETCH_{ADD,SUB,AND,OR,XOR,NAND}(ptr, value)   return previous value
//   VX_SYNC_{ADD,SUB,AND,OR,XOR,NAND}_FETCH(ptr, value)   return new value
//   VX_SYNC_BOOL_COMPARE_AND_SWAP(ptr, compare, exchange) returns bool success
//   VX_SYNC_VAL_COMPARE_AND_SWAP (ptr, compare, exchange) returns previous value
//   VX_SYNC_SYNCHRONIZE()                                 full hardware fence
//   VX_SYNC_LOCK_TEST_AND_SET(ptr, value)                 ACQUIRE barrier only.
//       Atomically stores value and returns the previous one. On some targets
//       only the value 1 can be stored; it is a lock primitive, not a general
//       exchange.
//   VX_SYNC_LOCK_RELEASE(ptr)                             RELEASE barrier only.
//       Stores 0.
//
// Operand sizes are 1, 2, 4, 8 (and 16 where the target has a 16 byte CAS).

#if defined(__GNUC__) && ((__GNUC__ > 4) || (__GNUC__ == 4 && __GNUC_MINOR__ >= 4))
    // Clang advertises GCC 4.2 via __GNUC_MINOR__, so also accept it directly;
    // it has supported __sync_* since its first releases.
    #define VX_SYNC_BUILTINS_AVAILABLE
#elif defined(__clang__)
    #define VX_SYNC_BUILTINS_AVAILABLE
#endif

#if defined(VX_SYNC_BUILTINS_AVAILABLE)

    #define VX_SYNC_FETCH_ADD(ptr, value)  __sync_fetch_and_add(ptr, value)
    #define VX_SYNC_FETCH_SUB(ptr, value)  __sync_fetch_and_sub(ptr, value)
    #define VX_SYNC_FETCH_AND(ptr, value)  __sync_fetch_and_and(ptr, value)
    #define VX_SYNC_FETCH_OR(ptr, value)   __sync_fetch_and_or(ptr, value)
    #define VX_SYNC_FETCH_XOR(ptr, value)  __sync_fetch_and_xor(ptr, value)
    #define VX_SYNC_FETCH_NAND(ptr, value) __sync_fetch_and_nand(ptr, value)

    #define VX_SYNC_ADD_FETCH(ptr, value)  __sync_add_and_fetch(ptr, value)
    #define VX_SYNC_SUB_FETCH(ptr, value)  __sync_sub_and_fetch(ptr, value)
    #define VX_SYNC_AND_FETCH(ptr, value)  __sync_and_and_fetch(ptr, value)
    #define VX_SYNC_OR_FETCH(ptr, value)   __sync_or_and_fetch(ptr, value)
    #define VX_SYNC_XOR_FETCH(ptr, value)  __sync_xor_and_fetch(ptr, value)
    #define VX_SYNC_NAND_FETCH(ptr, value) __sync_nand_and_fetch(ptr, value)

    #define VX_SYNC_BOOL_COMPARE_AND_SWAP(ptr, compare, exchange) \
        __sync_bool_compare_and_swap(ptr, compare, exchange)
    #define VX_SYNC_VAL_COMPARE_AND_SWAP(ptr, compare, exchange) \
        __sync_val_compare_and_swap(ptr, compare, exchange)

    #define VX_SYNC_SYNCHRONIZE() __sync_synchronize()

    #define VX_SYNC_LOCK_TEST_AND_SET(ptr, value) __sync_lock_test_and_set(ptr, value)
    #define VX_SYNC_LOCK_RELEASE(ptr)             __sync_lock_release(ptr)

#endif // VX_SYNC_BUILTINS_AVAILABLE
