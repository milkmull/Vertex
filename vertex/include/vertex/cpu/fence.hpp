#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"
#include "vertex/config/intrinsics.hpp"
#include "vertex/cpu/memory_order.hpp"

namespace vx {
namespace cpu {

//=============================================================================
// compiler_barrier
//=============================================================================

namespace _fence_priv {

#if !defined(VX_COMPILER_BARRIER)

// Fallback for compilers without a barrier intrinsic. This is deliberately defined
// out of line in its own translation unit, so the compiler must treat a call to it as
// a barrier. Note: LTO / whole-program optimization may inline the empty body and
// remove the barrier.
VX_API void compiler_barrier_impl() noexcept;

#endif

} // namespace _fence_priv

// https://github.com/libsdl-org/SDL/blob/c8da179691f909734cd1b124c930e49311428996/include/SDL3/SDL_atomic.h#L157

template <memory_order Order>
VX_FORCE_INLINE void compiler_barrier() noexcept
{
    if constexpr (Order != memory_order::relaxed)
    {
#if defined(VX_COMPILER_BARRIER)
        VX_COMPILER_BARRIER();
#else
        _fence_priv::compiler_barrier_impl();
#endif
    }
}

//=============================================================================
// thread_fence
//=============================================================================

//=============================================================================
// thread_fence
//=============================================================================

#if defined(__SUNPRO_CC) && (__SUNPRO_CC >= 0x5120)
    #include <mbarrier.h>
#endif

namespace _fence_priv {

// x86 / x64 (ARM64EC defines _M_X64 but is an ARM CPU)
#if !defined(_M_ARM64EC) && \
    (defined(__x86_64__) || defined(__i386__) || defined(_M_X64) || defined(_M_IX86))
    #define VX_PRIV_FENCE_X86
#endif

// TSAN does not understand inline asm fences; it must see __atomic_thread_fence.
#if defined(__SANITIZE_THREAD__)
    #define VX_PRIV_FENCE_TSAN
#elif defined(__has_feature)
    #if __has_feature(thread_sanitizer)
        #define VX_PRIV_FENCE_TSAN
    #endif
#endif

// 32-bit ARM architecture version (same deduction Boost does)
#if defined(__arm__) && (defined(__GNUC__) || defined(__clang__))
    #if defined(__ARM_ARCH)
        #define VX_PRIV_FENCE_ARM_ARCH __ARM_ARCH
    #elif defined(__ARM_ARCH_8A__)
        #define VX_PRIV_FENCE_ARM_ARCH 8
    #elif defined(__ARM_ARCH_7__) || defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_7R__) || \
        defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7EM__) || defined(__ARM_ARCH_7S__)
        #define VX_PRIV_FENCE_ARM_ARCH 7
    #elif defined(__ARM_ARCH_6__) || defined(__ARM_ARCH_6J__) || defined(__ARM_ARCH_6K__) || \
        defined(__ARM_ARCH_6T2__) || defined(__ARM_ARCH_6Z__) || defined(__ARM_ARCH_6ZK__)
        #define VX_PRIV_FENCE_ARM_ARCH 6
    #else
        #define VX_PRIV_FENCE_ARM_ARCH 0
    #endif
#endif

// Order is never relaxed or consume here.
template <memory_order Order>
VX_FORCE_INLINE void hardware_fence() noexcept
{
//-------------------------------------------------------------------------
// x86 with GNU-style asm (GCC, Clang, clang-cl, ICC). Also covers GCC < 4.7.
//-------------------------------------------------------------------------
#if defined(VX_PRIV_FENCE_X86) && (defined(__GNUC__) || defined(__clang__)) && \
    !defined(VX_PRIV_FENCE_TSAN)

    if constexpr (Order == memory_order::seq_cst)
    {
        // Dummy lock-prefixed RMW on a private stack slot: a full barrier, and
        // faster than mfence on most modern x86 CPUs. Initialized only for valgrind.
        unsigned char dummy = 0u;
        __asm__ __volatile__("lock; notb %0" : "+m"(dummy) : : "memory");
    }
    else
    {
        // TSO: acquire/release/acq_rel only need to stop the compiler.
        __asm__ __volatile__("" ::: "memory");
    }

//-------------------------------------------------------------------------
// Compiler builtins (every architecture, including x86 under TSAN)
//-------------------------------------------------------------------------
#elif defined(VX_ATOMIC_BUILTINS_AVAILABLE)

    // memory_order's enumerators are the __ATOMIC_* values in this configuration.
    VX_ATOMIC_THREAD_FENCE(static_cast<int>(Order));

//-------------------------------------------------------------------------
// MSVC
//-------------------------------------------------------------------------
#elif defined(VX_INTERLOCKED_AVAILABLE) && defined(VX_PRIV_FENCE_X86)

    if constexpr (Order == memory_order::seq_cst)
    {
        // Avoid _mm_mfence and __faststorefence (the latter hits [rsp] and can
        // create a false dependency with live stack data).
        long dummy = 0;
        static_cast<void>(VX_INTERLOCKED_EXCHANGE_ADD32(&dummy, 1));
    }
    else
    {
        VX_COMPILER_BARRIER();
    }

#elif defined(_MSC_VER) && (defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC))

    VX_COMPILER_BARRIER();
    #if defined(_M_ARM64) || defined(_M_ARM64EC)
    if constexpr (Order == memory_order::acquire)
        __dmb(0x9); // _ARM64_BARRIER_ISHLD
    else
        __dmb(0xB); // _ARM64_BARRIER_ISH
    #else
    __dmb(0xB); // _ARM_BARRIER_ISH (ARMv7 has no ishld)
    #endif
    VX_COMPILER_BARRIER();

//-------------------------------------------------------------------------
// GCC-style inline asm, for compilers without __atomic (GCC < 4.7, etc.)
//-------------------------------------------------------------------------
#elif defined(__GNUC__) && defined(__aarch64__)

    if constexpr (Order == memory_order::acquire)
        __asm__ __volatile__("dmb ishld" ::: "memory");
    else
        __asm__ __volatile__("dmb ish" ::: "memory");

#elif defined(VX_PRIV_FENCE_ARM_ARCH) && (VX_PRIV_FENCE_ARM_ARCH >= 7)

    #if (VX_PRIV_FENCE_ARM_ARCH >= 8) && !defined(__ARM_ARCH_8M_BASE__) && \
        !defined(__ARM_ARCH_8M_MAIN__)
    if constexpr (Order == memory_order::acquire)
        __asm__ __volatile__("dmb ishld" ::: "memory");
    else
        __asm__ __volatile__("dmb ish" ::: "memory");
    #else
    __asm__ __volatile__("dmb ish" ::: "memory");
    #endif

#elif defined(VX_PRIV_FENCE_ARM_ARCH) && (VX_PRIV_FENCE_ARM_ARCH == 6) && !defined(__thumb__)

    // CP15 barrier. Not available in Thumb mode; that case reaches __sync below.
    __asm__ __volatile__("mcr p15, 0, %0, c7, c10, 5" : : "r"(0) : "memory");

#elif (defined(__GNUC__) || defined(__ibmxl__) || defined(__IBMCPP__)) && \
    (defined(__powerpc__) || defined(__ppc__) || defined(__PPC__) || defined(__POWERPC__))

    #if defined(__powerpc64__) || defined(__PPC64__)
    if constexpr (Order == memory_order::seq_cst)
        __asm__ __volatile__("sync" ::: "memory"); // lwsync does not order store->load
    else
        __asm__ __volatile__("lwsync" ::: "memory");
    #else
    __asm__ __volatile__("sync" ::: "memory");
    #endif

#elif (defined(__GNUC__) || defined(__SUNPRO_CC)) && (defined(__sparcv8plus) || defined(__sparc_v9__))

    if constexpr (Order == memory_order::release)
        __asm__ __volatile__("membar #StoreStore | #LoadStore" ::: "memory");
    else if constexpr (Order == memory_order::acquire)
        __asm__ __volatile__("membar #LoadLoad | #LoadStore" ::: "memory");
    else if constexpr (Order == memory_order::acq_rel)
        __asm__ __volatile__("membar #LoadLoad | #LoadStore | #StoreStore" ::: "memory");
    else
        __asm__ __volatile__("membar #Sync" ::: "memory");

#elif defined(__GNUC__) && defined(__alpha__)

    __asm__ __volatile__("mb" ::: "memory");

//-------------------------------------------------------------------------
// Solaris Studio 12.1+ on anything not handled above
//-------------------------------------------------------------------------
#elif defined(__SUNPRO_CC) && (__SUNPRO_CC >= 0x5120)

    if constexpr (Order == memory_order::acquire)
        __machine_acq_barrier();
    else if constexpr (Order == memory_order::release)
        __machine_rel_barrier();
    else
        __machine_rw_barrier();

//-------------------------------------------------------------------------
// Last resort: full barrier
//-------------------------------------------------------------------------
#elif defined(VX_SYNC_BUILTINS_AVAILABLE)

    VX_SYNC_SYNCHRONIZE();

#else
    #error "vertex: no thread_fence implementation for this compiler/architecture"
#endif
}

} // namespace _fence_priv

// Inter-thread fence: emits whatever CPU fence the order needs and is also a
// compiler barrier. Contrast with compiler_barrier(), which emits no CPU fence.
template <memory_order Order>
VX_FORCE_INLINE void thread_fence() noexcept
{
    // A fence carries no data dependency, so consume is acquire.
    constexpr memory_order order =
        (Order == memory_order::consume) ? memory_order::acquire : Order;

    if constexpr (order != memory_order::relaxed)
    {
        _fence_priv::hardware_fence<order>();
    }
}

#undef VX_PRIV_FENCE_X86
#undef VX_PRIV_FENCE_TSAN
#undef VX_PRIV_FENCE_ARM_ARCH

} // namespace cpu
} // namespace vx
