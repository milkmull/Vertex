#pragma once

#include "vertex/config/compiler.hpp"

// Port of the define logic of
// https://github.com/boostorg/atomic/blob/8903e3ab03ab2f08c287608f204770f70cd1d6e9/include/boost/atomic/detail/interlocked.hpp

#if defined(_WIN32) || defined(_WIN32_WCE)

    #if defined(_WIN32_WCE)

    // Windows CE 6.0+ exposes the _Interlocked* intrinsics (volatile signature).
    // Older CE only has the plain Interlocked* functions, which take non-volatile pointers.

        #if _WIN32_WCE >= 0x600

extern "C" long __cdecl _InterlockedCompareExchange(volatile long*, long, long);
extern "C" long __cdecl _InterlockedExchangeAdd(volatile long*, long);
extern "C" long __cdecl _InterlockedExchange(volatile long*, long);
extern "C" long __cdecl _InterlockedIncrement(volatile long*);
extern "C" long __cdecl _InterlockedDecrement(volatile long*);

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare) _InterlockedCompareExchange((long*)(dest), (long)(exchange), (long)(compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(dest, addend)                _InterlockedExchangeAdd((long*)(dest), (long)(addend))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, newval)                    _InterlockedExchange((long*)(dest), (long)(newval))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(dest)                           _InterlockedIncrement((long*)(dest))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32(dest)                           _InterlockedDecrement((long*)(dest))

        #else // _WIN32_WCE >= 0x600

extern "C" long __cdecl InterlockedCompareExchange(long*, long, long);
extern "C" long __cdecl InterlockedExchangeAdd(long*, long);
extern "C" long __cdecl InterlockedExchange(long*, long);
extern "C" long __cdecl InterlockedIncrement(long*);
extern "C" long __cdecl InterlockedDecrement(long*);

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare) InterlockedCompareExchange((long*)(dest), (long)(exchange), (long)(compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(dest, addend)                InterlockedExchangeAdd((long*)(dest), (long)(addend))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, newval)                    InterlockedExchange((long*)(dest), (long)(newval))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(dest)                           InterlockedIncrement((long*)(dest))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32(dest)                           InterlockedDecrement((long*)(dest))

        #endif // _WIN32_WCE >= 0x600

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER(dest, exchange, compare) \
            ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32((long*)(dest), (long)(exchange), (long)(compare)))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER(dest, exchange) \
            ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32((long*)(dest), (long)(exchange)))

    // MSVC 2003+ can use the _Interlocked* intrinsics. Before MSVC 2005 (1400) there is
    // no <intrin.h>, so the 32 bit intrinsics are declared by hand below.

    #elif defined(_MSC_VER) && _MSC_VER >= 1310

        #if _MSC_VER < 1400

extern "C" long __cdecl _InterlockedCompareExchange(volatile long*, long, long);
extern "C" long __cdecl _InterlockedExchangeAdd(volatile long*, long);
extern "C" long __cdecl _InterlockedExchange(volatile long*, long);
extern "C" long __cdecl _InterlockedIncrement(volatile long*);
extern "C" long __cdecl _InterlockedDecrement(volatile long*);

            #if defined(VX_COMPILER_MSVC)
                #pragma intrinsic(_InterlockedCompareExchange)
                #pragma intrinsic(_InterlockedExchangeAdd)
                #pragma intrinsic(_InterlockedExchange)
                #pragma intrinsic(_InterlockedIncrement)
                #pragma intrinsic(_InterlockedDecrement)
            #endif

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare) _InterlockedCompareExchange((long*)(dest), (long)(exchange), (long)(compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(dest, addend)                _InterlockedExchangeAdd((long*)(dest), (long)(addend))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, newval)                    _InterlockedExchange((long*)(dest), (long)(newval))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(dest)                           _InterlockedIncrement((long*)(dest))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32(dest)                           _InterlockedDecrement((long*)(dest))

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER(dest, exchange, compare) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32((long*)(dest), (long)(exchange), (long)(compare)))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER(dest, exchange) ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32((long*)(dest), (long)(exchange)))

        #else // _MSC_VER < 1400

            #include <intrin.h>

        // Only genuine MSVC needs (and understands) #pragma intrinsic. Compilers that merely
        // define _MSC_VER (clang-cl, Intel) skip these, which is why the guard is
        // VX_COMPILER_MSVC and not _MSC_VER.

            #if defined(VX_COMPILER_MSVC)
                #pragma intrinsic(_InterlockedCompareExchange)
                #pragma intrinsic(_InterlockedExchangeAdd)
                #pragma intrinsic(_InterlockedExchange)
                #pragma intrinsic(_InterlockedIncrement)
                #pragma intrinsic(_InterlockedDecrement)
                #pragma intrinsic(_InterlockedAnd)
                #pragma intrinsic(_InterlockedOr)
                #pragma intrinsic(_InterlockedXor)
                #pragma intrinsic(_interlockedbittestandset)
                #pragma intrinsic(_interlockedbittestandreset)
            #endif

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare) _InterlockedCompareExchange((long*)(dest), (long)(exchange), (long)(compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(dest, addend)                _InterlockedExchangeAdd((long*)(dest), (long)(addend))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, newval)                    _InterlockedExchange((long*)(dest), (long)(newval))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(dest)                           _InterlockedIncrement((long*)(dest))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32(dest)                           _InterlockedDecrement((long*)(dest))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32(dest, arg)                            _InterlockedAnd((long*)(dest), (long)(arg))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32(dest, arg)                             _InterlockedOr((long*)(dest), (long)(arg))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32(dest, arg)                            _InterlockedXor((long*)(dest), (long)(arg))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS32(dest, arg)                            _interlockedbittestandset((long*)(dest), (long)(arg))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR32(dest, arg)                            _interlockedbittestandreset((long*)(dest), (long)(arg))

        // ARM64EC defines _M_AMD64 as well but is not x64 and lacks x64-only intrinsics.
        // Every x64 check in this file therefore excludes _M_ARM64EC. It takes the ARM
        // path further down instead.

            #if defined(_M_AMD64) && !defined(_M_ARM64EC)
                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_interlockedbittestandset64)
                    #pragma intrinsic(_interlockedbittestandreset64)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS64(dest, arg) _interlockedbittestandset64((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR64(dest, arg) _interlockedbittestandreset64((__int64*)(dest), (__int64)(arg))
            #endif // defined(_M_AMD64) && !defined(_M_ARM64EC)

        // 64 bit compare-exchange is available on x64, IA64, and on x86 from Pentium
        // onwards (cmpxchg8b). 32 bit x86 has no other 64 bit interlocked intrinsics.

            #if (defined(_M_IX86) && _M_IX86 >= 500) || (defined(_M_AMD64) && !defined(_M_ARM64EC)) || defined(_M_IA64)
                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedCompareExchange64)
                #endif
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(dest, exchange, compare) _InterlockedCompareExchange64((__int64*)(dest), (__int64)(exchange), (__int64)(compare))
            #endif

            #if _MSC_VER >= 1600

            // MSVC 2010 and later provide intrinsics for 8 and 16 bit integers.
            // Note that for each bit count these macros must be either all defined or all not defined.
            // Otherwise atomic operations will be implemented inconsistently.

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedCompareExchange8)
                    #pragma intrinsic(_InterlockedExchangeAdd8)
                    #pragma intrinsic(_InterlockedExchange8)
                    #pragma intrinsic(_InterlockedAnd8)
                    #pragma intrinsic(_InterlockedOr8)
                    #pragma intrinsic(_InterlockedXor8)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8(dest, exchange, compare) _InterlockedCompareExchange8((char*)(dest), (char)(exchange), (char)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8(dest, addend)                _InterlockedExchangeAdd8((char*)(dest), (char)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8(dest, newval)                    _InterlockedExchange8((char*)(dest), (char)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8(dest, arg)                            _InterlockedAnd8((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8(dest, arg)                             _InterlockedOr8((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8(dest, arg)                            _InterlockedXor8((char*)(dest), (char)(arg))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedCompareExchange16)
                    #pragma intrinsic(_InterlockedExchangeAdd16)
                    #pragma intrinsic(_InterlockedExchange16)
                    #pragma intrinsic(_InterlockedAnd16)
                    #pragma intrinsic(_InterlockedOr16)
                    #pragma intrinsic(_InterlockedXor16)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16(dest, exchange, compare) _InterlockedCompareExchange16((short*)(dest), (short)(exchange), (short)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16(dest, addend)                _InterlockedExchangeAdd16((short*)(dest), (short)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16(dest, newval)                    _InterlockedExchange16((short*)(dest), (short)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16(dest, arg)                            _InterlockedAnd16((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16(dest, arg)                             _InterlockedOr16((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16(dest, arg)                            _InterlockedXor16((short*)(dest), (short)(arg))

            #endif // _MSC_VER >= 1600

        // 64 bit targets: native 64 bit intrinsics, and pointer operations use the
        // *Pointer intrinsics.

            #if (defined(_M_AMD64) && !defined(_M_ARM64EC)) || defined(_M_IA64)

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedExchangeAdd64)
                    #pragma intrinsic(_InterlockedExchange64)
                    #pragma intrinsic(_InterlockedAnd64)
                    #pragma intrinsic(_InterlockedOr64)
                    #pragma intrinsic(_InterlockedXor64)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64(dest, addend) _InterlockedExchangeAdd64((__int64*)(dest), (__int64)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(dest, newval)     _InterlockedExchange64((__int64*)(dest), (__int64)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64(dest, arg)             _InterlockedAnd64((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64(dest, arg)              _InterlockedOr64((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64(dest, arg)             _InterlockedXor64((__int64*)(dest), (__int64)(arg))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedCompareExchangePointer)
                    #pragma intrinsic(_InterlockedExchangePointer)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER(dest, exchange, compare) _InterlockedCompareExchangePointer((void**)(dest), (void*)(exchange), (void*)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER(dest, newval)                    _InterlockedExchangePointer((void**)(dest), (void*)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER(dest, byte_offset)           ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64((long*)(dest), byte_offset))

            // 32 bit x86: pointers are 32 bits wide, so the pointer macros reuse the 32 bit
            // intrinsics.

            #elif defined(_M_IX86)

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER(dest, exchange, compare) ((void*)_InterlockedCompareExchange((long*)(dest), (long)(exchange), (long)(compare)))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER(dest, newval)                    ((void*)_InterlockedExchange((long*)(dest), (long)(newval)))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER(dest, byte_offset)           ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32((long*)(dest), byte_offset))

            #endif

        // ARM, ARM64 and ARM64EC (MSVC 2012+) have per-order intrinsics:
        //   _nf  = no fence (relaxed), _acq = acquire, _rel = release.
        // The unsuffixed intrinsics are full barriers (seq_cst).

            #if _MSC_VER >= 1700 && (defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedExchangeAdd64)
                    #pragma intrinsic(_InterlockedExchange64)
                    #pragma intrinsic(_InterlockedAnd64)
                    #pragma intrinsic(_InterlockedOr64)
                    #pragma intrinsic(_InterlockedXor64)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64(dest, addend) _InterlockedExchangeAdd64((__int64*)(dest), (__int64)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(dest, newval)     _InterlockedExchange64((__int64*)(dest), (__int64)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64(dest, arg)             _InterlockedAnd64((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64(dest, arg)              _InterlockedOr64((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64(dest, arg)             _InterlockedXor64((__int64*)(dest), (__int64)(arg))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedCompareExchange8_nf)
                    #pragma intrinsic(_InterlockedCompareExchange8_acq)
                    #pragma intrinsic(_InterlockedCompareExchange8_rel)
                    #pragma intrinsic(_InterlockedCompareExchange16_nf)
                    #pragma intrinsic(_InterlockedCompareExchange16_acq)
                    #pragma intrinsic(_InterlockedCompareExchange16_rel)
                    #pragma intrinsic(_InterlockedCompareExchange_nf)
                    #pragma intrinsic(_InterlockedCompareExchange_acq)
                    #pragma intrinsic(_InterlockedCompareExchange_rel)
                    #pragma intrinsic(_InterlockedCompareExchange64)
                    #pragma intrinsic(_InterlockedCompareExchange64_nf)
                    #pragma intrinsic(_InterlockedCompareExchange64_acq)
                    #pragma intrinsic(_InterlockedCompareExchange64_rel)
                    #pragma intrinsic(_InterlockedCompareExchangePointer)
                    #pragma intrinsic(_InterlockedCompareExchangePointer_nf)
                    #pragma intrinsic(_InterlockedCompareExchangePointer_acq)
                    #pragma intrinsic(_InterlockedCompareExchangePointer_rel)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8_RELAXED(dest, exchange, compare) \
                    _InterlockedCompareExchange8_nf((char*)(dest), (char)(exchange), (char)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8_ACQUIRE(dest, exchange, compare) \
                    _InterlockedCompareExchange8_acq((char*)(dest), (char)(exchange), (char)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE8_RELEASE(dest, exchange, compare) \
                    _InterlockedCompareExchange8_rel((char*)(dest), (char)(exchange), (char)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_RELAXED(dest, exchange, compare) \
                    _InterlockedCompareExchange16_nf((short*)(dest), (short)(exchange), (short)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_ACQUIRE(dest, exchange, compare) \
                    _InterlockedCompareExchange16_acq((short*)(dest), (short)(exchange), (short)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_RELEASE(dest, exchange, compare) \
                    _InterlockedCompareExchange16_rel((short*)(dest), (short)(exchange), (short)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_RELAXED(dest, exchange, compare) \
                    _InterlockedCompareExchange_nf((long*)(dest), (long)(exchange), (long)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_ACQUIRE(dest, exchange, compare) \
                    _InterlockedCompareExchange_acq((long*)(dest), (long)(exchange), (long)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_RELEASE(dest, exchange, compare) \
                    _InterlockedCompareExchange_rel((long*)(dest), (long)(exchange), (long)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(dest, exchange, compare) \
                    _InterlockedCompareExchange64((__int64*)(dest), (__int64)(exchange), (__int64)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELAXED(dest, exchange, compare) \
                    _InterlockedCompareExchange64_nf((__int64*)(dest), (__int64)(exchange), (__int64)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_ACQUIRE(dest, exchange, compare) \
                    _InterlockedCompareExchange64_acq((__int64*)(dest), (__int64)(exchange), (__int64)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELEASE(dest, exchange, compare) \
                    _InterlockedCompareExchange64_rel((__int64*)(dest), (__int64)(exchange), (__int64)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER(dest, exchange, compare) \
                    _InterlockedCompareExchangePointer((void**)(dest), (void*)(exchange), (void*)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER_RELAXED(dest, exchange, compare) \
                    _InterlockedCompareExchangePointer_nf((void**)(dest), (void*)(exchange), (void*)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER_ACQUIRE(dest, exchange, compare) \
                    _InterlockedCompareExchangePointer_acq((void**)(dest), (void*)(exchange), (void*)(compare))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER_RELEASE(dest, exchange, compare) \
                    _InterlockedCompareExchangePointer_rel((void**)(dest), (void*)(exchange), (void*)(compare))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedExchangeAdd8_nf)
                    #pragma intrinsic(_InterlockedExchangeAdd8_acq)
                    #pragma intrinsic(_InterlockedExchangeAdd8_rel)
                    #pragma intrinsic(_InterlockedExchangeAdd16_nf)
                    #pragma intrinsic(_InterlockedExchangeAdd16_acq)
                    #pragma intrinsic(_InterlockedExchangeAdd16_rel)
                    #pragma intrinsic(_InterlockedExchangeAdd_nf)
                    #pragma intrinsic(_InterlockedExchangeAdd_acq)
                    #pragma intrinsic(_InterlockedExchangeAdd_rel)
                    #pragma intrinsic(_InterlockedExchangeAdd64_nf)
                    #pragma intrinsic(_InterlockedExchangeAdd64_acq)
                    #pragma intrinsic(_InterlockedExchangeAdd64_rel)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8_RELAXED(dest, addend)  _InterlockedExchangeAdd8_nf((char*)(dest), (char)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8_ACQUIRE(dest, addend)  _InterlockedExchangeAdd8_acq((char*)(dest), (char)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD8_RELEASE(dest, addend)  _InterlockedExchangeAdd8_rel((char*)(dest), (char)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_RELAXED(dest, addend) _InterlockedExchangeAdd16_nf((short*)(dest), (short)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_ACQUIRE(dest, addend) _InterlockedExchangeAdd16_acq((short*)(dest), (short)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_RELEASE(dest, addend) _InterlockedExchangeAdd16_rel((short*)(dest), (short)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELAXED(dest, addend) _InterlockedExchangeAdd_nf((long*)(dest), (long)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_ACQUIRE(dest, addend) _InterlockedExchangeAdd_acq((long*)(dest), (long)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELEASE(dest, addend) _InterlockedExchangeAdd_rel((long*)(dest), (long)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELAXED(dest, addend) _InterlockedExchangeAdd64_nf((__int64*)(dest), (__int64)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_ACQUIRE(dest, addend) _InterlockedExchangeAdd64_acq((__int64*)(dest), (__int64)(addend))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELEASE(dest, addend) _InterlockedExchangeAdd64_rel((__int64*)(dest), (__int64)(addend))

                #if defined(_M_ARM64) || defined(_M_ARM64EC)
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER(dest, byte_offset)         ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64((__int64*)(dest), byte_offset))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER_RELAXED(dest, byte_offset) ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELAXED((__int64*)(dest), byte_offset))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER_ACQUIRE(dest, byte_offset) ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_ACQUIRE((__int64*)(dest), byte_offset))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER_RELEASE(dest, byte_offset) ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELEASE((__int64*)(dest), byte_offset))
                #else
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER(dest, byte_offset)         ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32((long*)(dest), byte_offset))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER_RELAXED(dest, byte_offset) ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELAXED((long*)(dest), byte_offset))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER_ACQUIRE(dest, byte_offset) ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_ACQUIRE((long*)(dest), byte_offset))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER_RELEASE(dest, byte_offset) ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELEASE((long*)(dest), byte_offset))
                #endif

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedExchange8_nf)
                    #pragma intrinsic(_InterlockedExchange8_acq)
                    #pragma intrinsic(_InterlockedExchange16_nf)
                    #pragma intrinsic(_InterlockedExchange16_acq)
                    #pragma intrinsic(_InterlockedExchange_nf)
                    #pragma intrinsic(_InterlockedExchange_acq)
                    #pragma intrinsic(_InterlockedExchange64_nf)
                    #pragma intrinsic(_InterlockedExchange64_acq)
                    #pragma intrinsic(_InterlockedExchangePointer)
                    #pragma intrinsic(_InterlockedExchangePointer_nf)
                    #pragma intrinsic(_InterlockedExchangePointer_acq)
                    #if _MSC_VER >= 1800
                        #pragma intrinsic(_InterlockedExchange8_rel)
                        #pragma intrinsic(_InterlockedExchange16_rel)
                        #pragma intrinsic(_InterlockedExchange_rel)
                        #pragma intrinsic(_InterlockedExchange64_rel)
                        #pragma intrinsic(_InterlockedExchangePointer_rel)
                    #endif
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8_RELAXED(dest, newval)        _InterlockedExchange8_nf((char*)(dest), (char)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8_ACQUIRE(dest, newval)        _InterlockedExchange8_acq((char*)(dest), (char)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_RELAXED(dest, newval)       _InterlockedExchange16_nf((short*)(dest), (short)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_ACQUIRE(dest, newval)       _InterlockedExchange16_acq((short*)(dest), (short)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELAXED(dest, newval)       _InterlockedExchange_nf((long*)(dest), (long)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_ACQUIRE(dest, newval)       _InterlockedExchange_acq((long*)(dest), (long)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELAXED(dest, newval)       _InterlockedExchange64_nf((__int64*)(dest), (__int64)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_ACQUIRE(dest, newval)       _InterlockedExchange64_acq((__int64*)(dest), (__int64)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER(dest, newval)         _InterlockedExchangePointer((void**)(dest), (void*)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER_RELAXED(dest, newval) _InterlockedExchangePointer_nf((void**)(dest), (void*)(newval))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER_ACQUIRE(dest, newval) _InterlockedExchangePointer_acq((void**)(dest), (void*)(newval))

            // The _rel variants of Exchange only arrived in MSVC 2013 (1800). Before that, fall
            // back to the full barrier version, which is stronger than release, so still correct.

                #if _MSC_VER >= 1800
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8_RELEASE(dest, newval)        _InterlockedExchange8_rel((char*)(dest), (char)(newval))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_RELEASE(dest, newval)       _InterlockedExchange16_rel((short*)(dest), (short)(newval))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELEASE(dest, newval)       _InterlockedExchange_rel((long*)(dest), (long)(newval))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELEASE(dest, newval)       _InterlockedExchange64_rel((__int64*)(dest), (__int64)(newval))
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER_RELEASE(dest, newval) _InterlockedExchangePointer_rel((void**)(dest), (void*)(newval))
                #else
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8_RELEASE(dest, newval)        VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE8(dest, newval)
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_RELEASE(dest, newval)       VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16(dest, newval)
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELEASE(dest, newval)       VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, newval)
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELEASE(dest, newval)       VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(dest, newval)
                    #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER_RELEASE(dest, newval) VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER(dest, newval)
                #endif

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedAnd8_nf)
                    #pragma intrinsic(_InterlockedAnd8_acq)
                    #pragma intrinsic(_InterlockedAnd8_rel)
                    #pragma intrinsic(_InterlockedAnd16_nf)
                    #pragma intrinsic(_InterlockedAnd16_acq)
                    #pragma intrinsic(_InterlockedAnd16_rel)
                    #pragma intrinsic(_InterlockedAnd_nf)
                    #pragma intrinsic(_InterlockedAnd_acq)
                    #pragma intrinsic(_InterlockedAnd_rel)
                    #pragma intrinsic(_InterlockedAnd64_nf)
                    #pragma intrinsic(_InterlockedAnd64_acq)
                    #pragma intrinsic(_InterlockedAnd64_rel)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8_RELAXED(dest, arg)  _InterlockedAnd8_nf((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8_ACQUIRE(dest, arg)  _InterlockedAnd8_acq((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND8_RELEASE(dest, arg)  _InterlockedAnd8_rel((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_RELAXED(dest, arg) _InterlockedAnd16_nf((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_ACQUIRE(dest, arg) _InterlockedAnd16_acq((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_RELEASE(dest, arg) _InterlockedAnd16_rel((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_RELAXED(dest, arg) _InterlockedAnd_nf((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_ACQUIRE(dest, arg) _InterlockedAnd_acq((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_RELEASE(dest, arg) _InterlockedAnd_rel((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_RELAXED(dest, arg) _InterlockedAnd64_nf((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_ACQUIRE(dest, arg) _InterlockedAnd64_acq((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_RELEASE(dest, arg) _InterlockedAnd64_rel((__int64*)(dest), (__int64)(arg))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedOr8_nf)
                    #pragma intrinsic(_InterlockedOr8_acq)
                    #pragma intrinsic(_InterlockedOr8_rel)
                    #pragma intrinsic(_InterlockedOr16_nf)
                    #pragma intrinsic(_InterlockedOr16_acq)
                    #pragma intrinsic(_InterlockedOr16_rel)
                    #pragma intrinsic(_InterlockedOr_nf)
                    #pragma intrinsic(_InterlockedOr_acq)
                    #pragma intrinsic(_InterlockedOr_rel)
                    #pragma intrinsic(_InterlockedOr64_nf)
                    #pragma intrinsic(_InterlockedOr64_acq)
                    #pragma intrinsic(_InterlockedOr64_rel)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8_RELAXED(dest, arg)  _InterlockedOr8_nf((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8_ACQUIRE(dest, arg)  _InterlockedOr8_acq((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR8_RELEASE(dest, arg)  _InterlockedOr8_rel((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_RELAXED(dest, arg) _InterlockedOr16_nf((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_ACQUIRE(dest, arg) _InterlockedOr16_acq((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_RELEASE(dest, arg) _InterlockedOr16_rel((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_RELAXED(dest, arg) _InterlockedOr_nf((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_ACQUIRE(dest, arg) _InterlockedOr_acq((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_RELEASE(dest, arg) _InterlockedOr_rel((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_RELAXED(dest, arg) _InterlockedOr64_nf((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_ACQUIRE(dest, arg) _InterlockedOr64_acq((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_RELEASE(dest, arg) _InterlockedOr64_rel((__int64*)(dest), (__int64)(arg))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_InterlockedXor8_nf)
                    #pragma intrinsic(_InterlockedXor8_acq)
                    #pragma intrinsic(_InterlockedXor8_rel)
                    #pragma intrinsic(_InterlockedXor16_nf)
                    #pragma intrinsic(_InterlockedXor16_acq)
                    #pragma intrinsic(_InterlockedXor16_rel)
                    #pragma intrinsic(_InterlockedXor_nf)
                    #pragma intrinsic(_InterlockedXor_acq)
                    #pragma intrinsic(_InterlockedXor_rel)
                    #pragma intrinsic(_InterlockedXor64_nf)
                    #pragma intrinsic(_InterlockedXor64_acq)
                    #pragma intrinsic(_InterlockedXor64_rel)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8_RELAXED(dest, arg)  _InterlockedXor8_nf((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8_ACQUIRE(dest, arg)  _InterlockedXor8_acq((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR8_RELEASE(dest, arg)  _InterlockedXor8_rel((char*)(dest), (char)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_RELAXED(dest, arg) _InterlockedXor16_nf((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_ACQUIRE(dest, arg) _InterlockedXor16_acq((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_RELEASE(dest, arg) _InterlockedXor16_rel((short*)(dest), (short)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_RELAXED(dest, arg) _InterlockedXor_nf((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_ACQUIRE(dest, arg) _InterlockedXor_acq((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_RELEASE(dest, arg) _InterlockedXor_rel((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_RELAXED(dest, arg) _InterlockedXor64_nf((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_ACQUIRE(dest, arg) _InterlockedXor64_acq((__int64*)(dest), (__int64)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_RELEASE(dest, arg) _InterlockedXor64_rel((__int64*)(dest), (__int64)(arg))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_interlockedbittestandset_nf)
                    #pragma intrinsic(_interlockedbittestandset_acq)
                    #pragma intrinsic(_interlockedbittestandset_rel)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS32_RELAXED(dest, arg) _interlockedbittestandset_nf((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS32_ACQUIRE(dest, arg) _interlockedbittestandset_acq((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTS32_RELEASE(dest, arg) _interlockedbittestandset_rel((long*)(dest), (long)(arg))

                #if defined(VX_COMPILER_MSVC)
                    #pragma intrinsic(_interlockedbittestandreset_nf)
                    #pragma intrinsic(_interlockedbittestandreset_acq)
                    #pragma intrinsic(_interlockedbittestandreset_rel)
                #endif

                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR32_RELAXED(dest, arg) _interlockedbittestandreset_nf((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR32_ACQUIRE(dest, arg) _interlockedbittestandreset_acq((long*)(dest), (long)(arg))
                #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_BTR32_RELEASE(dest, arg) _interlockedbittestandreset_rel((long*)(dest), (long)(arg))

            #endif // _MSC_VER >= 1700 && (defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC))

        #endif // _MSC_VER < 1400

    #else // defined(_MSC_VER) && _MSC_VER >= 1310

    // Declare just the kernel32 functions we need instead of including <windows.h>
    // (which is huge and defines macros like min/max). These must match the real Win32
    // signatures exactly: nothing checks them against the DLL.
    // extern "C" keeps the real symbol names, and __stdcall is the Win32 calling convention.
    // Note: if <windows.h> was included first and defines these names as macros, these
    // declarations will not compile.

        #if defined(__MINGW64__)
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT
        #else
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT __declspec(dllimport)
        #endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

extern "C" {

VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT long __stdcall InterlockedCompareExchange(volatile long*, long, long);
VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT long __stdcall InterlockedExchange(volatile long*, long);
VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT long __stdcall InterlockedExchangeAdd(volatile long*, long);
VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT long __stdcall InterlockedIncrement(volatile long*);
VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT long __stdcall InterlockedDecrement(volatile long*);

        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare) \
            ::vx::cpu::atomic::detail::InterlockedCompareExchange((long*)(dest), (long)(exchange), (long)(compare))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, newval) \
            ::vx::cpu::atomic::detail::InterlockedExchange((long*)(dest), (long)(newval))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(dest, addend) \
            ::vx::cpu::atomic::detail::InterlockedExchangeAdd((long*)(dest), (long)(addend))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(dest) \
            ::vx::cpu::atomic::detail::InterlockedIncrement((long*)(dest))
        #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_DECREMENT32(dest) \
            ::vx::cpu::atomic::detail::InterlockedDecrement((long*)(dest))

        #if defined(_WIN64)

VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT __int64 __stdcall InterlockedCompareExchange64(volatile __int64*, __int64, __int64);
VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT __int64 __stdcall InterlockedExchange64(volatile __int64*, __int64);
VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT __int64 __stdcall InterlockedExchangeAdd64(volatile __int64*, __int64);

VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT void* __stdcall InterlockedCompareExchangePointer(void* volatile*, void*, void*);
VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT void* __stdcall InterlockedExchangePointer(void* volatile*, void*);

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(dest, exchange, compare) \
                ::vx::cpu::atomic::detail::InterlockedCompareExchange64((__int64*)(dest), (__int64)(exchange), (__int64)(compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(dest, newval) \
                ::vx::cpu::atomic::detail::InterlockedExchange64((__int64*)(dest), (__int64)(newval))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64(dest, addend) \
                ::vx::cpu::atomic::detail::InterlockedExchangeAdd64((__int64*)(dest), (__int64)(addend))

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER(dest, exchange, compare) \
                ::vx::cpu::atomic::detail::InterlockedCompareExchangePointer((void**)(dest), (void*)(exchange), (void*)(compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER(dest, newval) \
                ::vx::cpu::atomic::detail::InterlockedExchangePointer((void**)(dest), (void*)(newval))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER(dest, byte_offset) \
                ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64((__int64*)(dest), byte_offset))

        #else // defined(_WIN64)

            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE_POINTER(dest, exchange, compare) ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(dest, exchange, compare))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_POINTER(dest, newval)                    ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(dest, newval))
            #define VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD_POINTER(dest, byte_offset)           ((void*)VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(dest, byte_offset))

        #endif // defined(_WIN64)

} // extern "C"

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx

        #undef VX_DETAIL_CPU_ATOMIC_INTERLOCKED_IMPORT

    #endif // defined(_MSC_VER)

#endif // defined(_WIN32) || defined(_WIN32_WCE)
