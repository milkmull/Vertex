#pragma once

#include "vertex/config/language.hpp"
#include "vertex/config/macro.hpp"
#include "vertex/config/os.hpp"

#if defined(_MSC_VER)
    #include <intrin.h>
#endif

// https://github.com/boostorg/atomic/blob/8903e3ab03ab2f08c287608f204770f70cd1d6e9/include/boost/atomic/detail/interlocked.hpp

//=========================================================================
// Windows Interlocked
//=========================================================================

#if defined(VX_OS_WINDOWS) && defined(_MSC_VER)

    // Floor. Everything below (8/16-bit intrinsics, CAS128, ARM _rel
    // exchange) is available from this version on.
    #if _MSC_VER < 1900
        #error "vertex: Windows interlocked support requires MSVC 2015 (_MSC_VER 1900) or newer"
    #endif

    // ARM64EC defines _M_AMD64 as well, so ARM must be tested first. These
    // flags only steer #if logic and are #undef'd at the end of the section.
    #if defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC)
        #define VX_DETAIL_CPU_ATOMIC_IL_ARM
    #elif defined(_M_AMD64) || defined(_M_X64)
        #define VX_DETAIL_CPU_ATOMIC_IL_X64
    #elif defined(_M_IX86)
        #define VX_DETAIL_CPU_ATOMIC_IL_X86
    #else
        #error "vertex: unsupported architecture for MSVC interlocked intrinsics"
    #endif

    #define VX_DETAIL_CPU_ATOMIC_HAVE_INTERLOCKED

//-----------------------------------------------------------------
// Full barrier (seq_cst), all architectures
//-----------------------------------------------------------------

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8(dest, exchange, compare) \
        _InterlockedCompareExchange8((volatile char*)(dest), (char)(exchange), (char)(compare))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8(dest, value) \
        _InterlockedExchange8((volatile char*)(dest), (char)(value))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8(dest, addend) \
        _InterlockedExchangeAdd8((volatile char*)(dest), (char)(addend))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8(dest, mask) \
        _InterlockedAnd8((volatile char*)(dest), (char)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8(dest, mask) \
        _InterlockedOr8((volatile char*)(dest), (char)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8(dest, mask) \
        _InterlockedXor8((volatile char*)(dest), (char)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16(dest, exchange, compare) \
        _InterlockedCompareExchange16((volatile short*)(dest), (short)(exchange), (short)(compare))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16(dest, value) \
        _InterlockedExchange16((volatile short*)(dest), (short)(value))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16(dest, addend) \
        _InterlockedExchangeAdd16((volatile short*)(dest), (short)(addend))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16(dest, mask) \
        _InterlockedAnd16((volatile short*)(dest), (short)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16(dest, mask) \
        _InterlockedOr16((volatile short*)(dest), (short)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16(dest, mask) \
        _InterlockedXor16((volatile short*)(dest), (short)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT16(dest) \
        _InterlockedIncrement16((volatile short*)(dest))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT16(dest) \
        _InterlockedDecrement16((volatile short*)(dest))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare) \
        _InterlockedCompareExchange((volatile long*)(dest), (long)(exchange), (long)(compare))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, value) \
        _InterlockedExchange((volatile long*)(dest), (long)(value))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(dest, addend) \
        _InterlockedExchangeAdd((volatile long*)(dest), (long)(addend))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32(dest, mask) \
        _InterlockedAnd((volatile long*)(dest), (long)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32(dest, mask) \
        _InterlockedOr((volatile long*)(dest), (long)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32(dest, mask) \
        _InterlockedXor((volatile long*)(dest), (long)(mask))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(dest) \
        _InterlockedIncrement((volatile long*)(dest))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32(dest) \
        _InterlockedDecrement((volatile long*)(dest))

    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS(dest, bit) \
        _interlockedbittestandset((volatile long*)(dest), (long)(bit))
    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR(dest, bit) \
        _interlockedbittestandreset((volatile long*)(dest), (long)(bit))

    // CAS64 exists everywhere (cmpxchg8b on x86; every MSVC x86 target has it).
    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(dest, exchange, compare) \
        _InterlockedCompareExchange64((volatile __int64*)(dest), (__int64)(exchange), (__int64)(compare))

    // The rest of the 64 bit set is not available on 32 bit x86.
    #if !defined(VX_DETAIL_CPU_ATOMIC_IL_X86)

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(dest, value) \
            _InterlockedExchange64((volatile __int64*)(dest), (__int64)(value))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64(dest, addend) \
            _InterlockedExchangeAdd64((volatile __int64*)(dest), (__int64)(addend))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64(dest, mask) \
            _InterlockedAnd64((volatile __int64*)(dest), (__int64)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64(dest, mask) \
            _InterlockedOr64((volatile __int64*)(dest), (__int64)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64(dest, mask) \
            _InterlockedXor64((volatile __int64*)(dest), (__int64)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT64(dest) \
            _InterlockedIncrement64((volatile __int64*)(dest))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT64(dest) \
            _InterlockedDecrement64((volatile __int64*)(dest))

    #endif

    // x64 only (not ARM64EC, which is why this tests the arch flag).
    #if defined(VX_DETAIL_CPU_ATOMIC_IL_X64)

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS64(dest, bit) \
            _interlockedbittestandset64((volatile __int64*)(dest), (__int64)(bit))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR64(dest, bit) \
            _interlockedbittestandreset64((volatile __int64*)(dest), (__int64)(bit))

    #endif

    #if defined(VX_DETAIL_CPU_ATOMIC_IL_X64) || defined(_M_ARM64) || defined(_M_ARM64EC)

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE128(dest, exchange_hi, exchange_lo, compare) \
            _InterlockedCompareExchange128((volatile __int64*)(dest), (__int64)(exchange_hi), (__int64)(exchange_lo), (__int64*)(compare))

    #endif

//-----------------------------------------------------------------
// Weak orders (ARM and ARM64 only)
//-----------------------------------------------------------------

    #if defined(VX_DETAIL_CPU_ATOMIC_IL_ARM)

        #define VX_DETAIL_CPU_ATOMIC_HAVE_INTERLOCKED_ORDER_VARIANTS

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8_RELAXED(dest, exchange, compare) \
            _InterlockedCompareExchange8_nf((volatile char*)(dest), (char)(exchange), (char)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8_ACQUIRE(dest, exchange, compare) \
            _InterlockedCompareExchange8_acq((volatile char*)(dest), (char)(exchange), (char)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8_RELEASE(dest, exchange, compare) \
            _InterlockedCompareExchange8_rel((volatile char*)(dest), (char)(exchange), (char)(compare))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8_RELAXED(dest, value) \
            _InterlockedExchange8_nf((volatile char*)(dest), (char)(value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8_ACQUIRE(dest, value) \
            _InterlockedExchange8_acq((volatile char*)(dest), (char)(value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8_RELEASE(dest, value) \
            _InterlockedExchange8_rel((volatile char*)(dest), (char)(value))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8_RELAXED(dest, addend) \
            _InterlockedExchangeAdd8_nf((volatile char*)(dest), (char)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8_ACQUIRE(dest, addend) \
            _InterlockedExchangeAdd8_acq((volatile char*)(dest), (char)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8_RELEASE(dest, addend) \
            _InterlockedExchangeAdd8_rel((volatile char*)(dest), (char)(addend))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8_RELAXED(dest, mask) \
            _InterlockedAnd8_nf((volatile char*)(dest), (char)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8_ACQUIRE(dest, mask) \
            _InterlockedAnd8_acq((volatile char*)(dest), (char)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8_RELEASE(dest, mask) \
            _InterlockedAnd8_rel((volatile char*)(dest), (char)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8_RELAXED(dest, mask) \
            _InterlockedOr8_nf((volatile char*)(dest), (char)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8_ACQUIRE(dest, mask) \
            _InterlockedOr8_acq((volatile char*)(dest), (char)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8_RELEASE(dest, mask) \
            _InterlockedOr8_rel((volatile char*)(dest), (char)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8_RELAXED(dest, mask) \
            _InterlockedXor8_nf((volatile char*)(dest), (char)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8_ACQUIRE(dest, mask) \
            _InterlockedXor8_acq((volatile char*)(dest), (char)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8_RELEASE(dest, mask) \
            _InterlockedXor8_rel((volatile char*)(dest), (char)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_RELAXED(dest, exchange, compare) \
            _InterlockedCompareExchange16_nf((volatile short*)(dest), (short)(exchange), (short)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_ACQUIRE(dest, exchange, compare) \
            _InterlockedCompareExchange16_acq((volatile short*)(dest), (short)(exchange), (short)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_RELEASE(dest, exchange, compare) \
            _InterlockedCompareExchange16_rel((volatile short*)(dest), (short)(exchange), (short)(compare))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_RELAXED(dest, value) \
            _InterlockedExchange16_nf((volatile short*)(dest), (short)(value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_ACQUIRE(dest, value) \
            _InterlockedExchange16_acq((volatile short*)(dest), (short)(value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_RELEASE(dest, value) \
            _InterlockedExchange16_rel((volatile short*)(dest), (short)(value))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_RELAXED(dest, addend) \
            _InterlockedExchangeAdd16_nf((volatile short*)(dest), (short)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_ACQUIRE(dest, addend) \
            _InterlockedExchangeAdd16_acq((volatile short*)(dest), (short)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_RELEASE(dest, addend) \
            _InterlockedExchangeAdd16_rel((volatile short*)(dest), (short)(addend))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_RELAXED(dest, mask) \
            _InterlockedAnd16_nf((volatile short*)(dest), (short)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_ACQUIRE(dest, mask) \
            _InterlockedAnd16_acq((volatile short*)(dest), (short)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_RELEASE(dest, mask) \
            _InterlockedAnd16_rel((volatile short*)(dest), (short)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_RELAXED(dest, mask) \
            _InterlockedOr16_nf((volatile short*)(dest), (short)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_ACQUIRE(dest, mask) \
            _InterlockedOr16_acq((volatile short*)(dest), (short)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_RELEASE(dest, mask) \
            _InterlockedOr16_rel((volatile short*)(dest), (short)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_RELAXED(dest, mask) \
            _InterlockedXor16_nf((volatile short*)(dest), (short)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_ACQUIRE(dest, mask) \
            _InterlockedXor16_acq((volatile short*)(dest), (short)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_RELEASE(dest, mask) \
            _InterlockedXor16_rel((volatile short*)(dest), (short)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT16_RELAXED(dest) _InterlockedIncrement16_nf((volatile short*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT16_ACQUIRE(dest) _InterlockedIncrement16_acq((volatile short*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT16_RELEASE(dest) _InterlockedIncrement16_rel((volatile short*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT16_RELAXED(dest) _InterlockedDecrement16_nf((volatile short*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT16_ACQUIRE(dest) _InterlockedDecrement16_acq((volatile short*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT16_RELEASE(dest) _InterlockedDecrement16_rel((volatile short*)(dest))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_RELAXED(dest, exchange, compare) \
            _InterlockedCompareExchange_nf((volatile long*)(dest), (long)(exchange), (long)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_ACQUIRE(dest, exchange, compare) \
            _InterlockedCompareExchange_acq((volatile long*)(dest), (long)(exchange), (long)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_RELEASE(dest, exchange, compare) \
            _InterlockedCompareExchange_rel((volatile long*)(dest), (long)(exchange), (long)(compare))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELAXED(dest, value) \
            _InterlockedExchange_nf((volatile long*)(dest), (long)(value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_ACQUIRE(dest, value) \
            _InterlockedExchange_acq((volatile long*)(dest), (long)(value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELEASE(dest, value) \
            _InterlockedExchange_rel((volatile long*)(dest), (long)(value))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELAXED(dest, addend) \
            _InterlockedExchangeAdd_nf((volatile long*)(dest), (long)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_ACQUIRE(dest, addend) \
            _InterlockedExchangeAdd_acq((volatile long*)(dest), (long)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELEASE(dest, addend) \
            _InterlockedExchangeAdd_rel((volatile long*)(dest), (long)(addend))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_RELAXED(dest, mask) \
            _InterlockedAnd_nf((volatile long*)(dest), (long)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_ACQUIRE(dest, mask) \
            _InterlockedAnd_acq((volatile long*)(dest), (long)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_RELEASE(dest, mask) \
            _InterlockedAnd_rel((volatile long*)(dest), (long)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_RELAXED(dest, mask) \
            _InterlockedOr_nf((volatile long*)(dest), (long)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_ACQUIRE(dest, mask) \
            _InterlockedOr_acq((volatile long*)(dest), (long)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_RELEASE(dest, mask) \
            _InterlockedOr_rel((volatile long*)(dest), (long)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_RELAXED(dest, mask) \
            _InterlockedXor_nf((volatile long*)(dest), (long)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_ACQUIRE(dest, mask) \
            _InterlockedXor_acq((volatile long*)(dest), (long)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_RELEASE(dest, mask) \
            _InterlockedXor_rel((volatile long*)(dest), (long)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32_RELAXED(dest) _InterlockedIncrement_nf((volatile long*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32_ACQUIRE(dest) _InterlockedIncrement_acq((volatile long*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32_RELEASE(dest) _InterlockedIncrement_rel((volatile long*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32_RELAXED(dest) _InterlockedDecrement_nf((volatile long*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32_ACQUIRE(dest) _InterlockedDecrement_acq((volatile long*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32_RELEASE(dest) _InterlockedDecrement_rel((volatile long*)(dest))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELAXED(dest, exchange, compare) \
            _InterlockedCompareExchange64_nf((volatile __int64*)(dest), (__int64)(exchange), (__int64)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_ACQUIRE(dest, exchange, compare) \
            _InterlockedCompareExchange64_acq((volatile __int64*)(dest), (__int64)(exchange), (__int64)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELEASE(dest, exchange, compare) \
            _InterlockedCompareExchange64_rel((volatile __int64*)(dest), (__int64)(exchange), (__int64)(compare))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELAXED(dest, value) \
            _InterlockedExchange64_nf((volatile __int64*)(dest), (__int64)(value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_ACQUIRE(dest, value) \
            _InterlockedExchange64_acq((volatile __int64*)(dest), (__int64)(value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELEASE(dest, value) \
            _InterlockedExchange64_rel((volatile __int64*)(dest), (__int64)(value))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELAXED(dest, addend) \
            _InterlockedExchangeAdd64_nf((volatile __int64*)(dest), (__int64)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_ACQUIRE(dest, addend) \
            _InterlockedExchangeAdd64_acq((volatile __int64*)(dest), (__int64)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELEASE(dest, addend) \
            _InterlockedExchangeAdd64_rel((volatile __int64*)(dest), (__int64)(addend))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_RELAXED(dest, mask) \
            _InterlockedAnd64_nf((volatile __int64*)(dest), (__int64)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_ACQUIRE(dest, mask) \
            _InterlockedAnd64_acq((volatile __int64*)(dest), (__int64)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_RELEASE(dest, mask) \
            _InterlockedAnd64_rel((volatile __int64*)(dest), (__int64)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_RELAXED(dest, mask) \
            _InterlockedOr64_nf((volatile __int64*)(dest), (__int64)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_ACQUIRE(dest, mask) \
            _InterlockedOr64_acq((volatile __int64*)(dest), (__int64)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_RELEASE(dest, mask) \
            _InterlockedOr64_rel((volatile __int64*)(dest), (__int64)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_RELAXED(dest, mask) \
            _InterlockedXor64_nf((volatile __int64*)(dest), (__int64)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_ACQUIRE(dest, mask) \
            _InterlockedXor64_acq((volatile __int64*)(dest), (__int64)(mask))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_RELEASE(dest, mask) \
            _InterlockedXor64_rel((volatile __int64*)(dest), (__int64)(mask))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT64_RELAXED(dest) _InterlockedIncrement64_nf((volatile __int64*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT64_ACQUIRE(dest) _InterlockedIncrement64_acq((volatile __int64*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT64_RELEASE(dest) _InterlockedIncrement64_rel((volatile __int64*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT64_RELAXED(dest) _InterlockedDecrement64_nf((volatile __int64*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT64_ACQUIRE(dest) _InterlockedDecrement64_acq((volatile __int64*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT64_RELEASE(dest) _InterlockedDecrement64_rel((volatile __int64*)(dest))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS_RELAXED(dest, bit) \
            _interlockedbittestandset_nf((volatile long*)(dest), (long)(bit))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS_ACQUIRE(dest, bit) \
            _interlockedbittestandset_acq((volatile long*)(dest), (long)(bit))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS_RELEASE(dest, bit) \
            _interlockedbittestandset_rel((volatile long*)(dest), (long)(bit))

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR_RELAXED(dest, bit) \
            _interlockedbittestandreset_nf((volatile long*)(dest), (long)(bit))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR_ACQUIRE(dest, bit) \
            _interlockedbittestandreset_acq((volatile long*)(dest), (long)(bit))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR_RELEASE(dest, bit) \
            _interlockedbittestandreset_rel((volatile long*)(dest), (long)(bit))

        #if defined(_M_ARM64) || defined(_M_ARM64EC)

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE128_RELAXED(dest, exchange_hi, exchange_lo, compare) \
                _InterlockedCompareExchange128_nf((volatile __int64*)(dest), (__int64)(exchange_hi), (__int64)(exchange_lo), (__int64*)(compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE128_ACQUIRE(dest, exchange_hi, exchange_lo, compare) \
                _InterlockedCompareExchange128_acq((volatile __int64*)(dest), (__int64)(exchange_hi), (__int64)(exchange_lo), (__int64*)(compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE128_RELEASE(dest, exchange_hi, exchange_lo, compare) \
                _InterlockedCompareExchange128_rel((volatile __int64*)(dest), (__int64)(exchange_hi), (__int64)(exchange_lo), (__int64*)(compare))

        #endif

    #endif // VX_DETAIL_CPU_ATOMIC_IL_ARM

    //-----------------------------------------------------------------
    // Pointer sized
    //-----------------------------------------------------------------

    // Built on the integer versions instead of the *Pointer intrinsics, which
    // are macros over the 32 bit ones on x86 anyway.
    #if defined(_WIN64)

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_PTR(dest, exchange, compare) \
            ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(dest, exchange, compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_PTR(dest, value) \
            ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(dest, value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_PTR(dest, byte_offset) \
            ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64(dest, byte_offset))

        #if defined(VX_DETAIL_CPU_ATOMIC_HAVE_INTERLOCKED_ORDER_VARIANTS)

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_PTR_RELAXED(dest, exchange, compare) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELAXED(dest, exchange, compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_PTR_RELAXED(dest, value) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELAXED(dest, value))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_PTR_RELAXED(dest, byte_offset) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELAXED(dest, byte_offset))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_PTR_ACQUIRE(dest, exchange, compare) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_ACQUIRE(dest, exchange, compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_PTR_ACQUIRE(dest, value) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_ACQUIRE(dest, value))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_PTR_ACQUIRE(dest, byte_offset) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_ACQUIRE(dest, byte_offset))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_PTR_RELEASE(dest, exchange, compare) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELEASE(dest, exchange, compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_PTR_RELEASE(dest, value) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELEASE(dest, value))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_PTR_RELEASE(dest, byte_offset) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELEASE(dest, byte_offset))

        #endif

    #else

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_PTR(dest, exchange, compare) \
            ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_PTR(dest, value) \
            ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, value))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_PTR(dest, byte_offset) \
            ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(dest, byte_offset))

        #if defined(VX_DETAIL_CPU_ATOMIC_HAVE_INTERLOCKED_ORDER_VARIANTS)

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_PTR_RELAXED(dest, exchange, compare) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_RELAXED(dest, exchange, compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_PTR_RELAXED(dest, value) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELAXED(dest, value))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_PTR_RELAXED(dest, byte_offset) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELAXED(dest, byte_offset))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_PTR_ACQUIRE(dest, exchange, compare) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_ACQUIRE(dest, exchange, compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_PTR_ACQUIRE(dest, value) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_ACQUIRE(dest, value))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_PTR_ACQUIRE(dest, byte_offset) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_ACQUIRE(dest, byte_offset))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_PTR_RELEASE(dest, exchange, compare) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_RELEASE(dest, exchange, compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_PTR_RELEASE(dest, value) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELEASE(dest, value))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_PTR_RELEASE(dest, byte_offset) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELEASE(dest, byte_offset))

        #endif

    #endif

    #undef VX_DETAIL_CPU_ATOMIC_IL_ARM
    #undef VX_DETAIL_CPU_ATOMIC_IL_X64
    #undef VX_DETAIL_CPU_ATOMIC_IL_X86

#endif // VX_OS_WINDOWS && _MSC_VER
