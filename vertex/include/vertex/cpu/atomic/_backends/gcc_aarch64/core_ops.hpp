/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/core_arch_ops_gcc_aarch64.hpp

#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/cpu/atomic/_backends/gcc_aarch64/common.hpp"
#include "vertex/cpu/atomic/_common/core_arch_ops_fwd.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/thread_sanitizer.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

// clang-format off

struct core_arch_ops_gcc_aarch64_base
{
    static constexpr bool full_cas_based = false;
    static constexpr bool is_always_lock_free = true;
};

// Due to bug https://gcc.gnu.org/bugzilla/show_bug.cgi?id=63359 we have to explicitly specify size of the registers
// to use in the asm blocks below. Use %w prefix for the 32-bit registers and %x for 64-bit ones.

// A note about compare_exchange implementations. Since failure_order must never include release semantics and
// must not be stronger than success_order, we can always use success_order to select instructions. Thus, when
// CAS fails, only the acquire semantics of success_order is applied, which may be stronger than failure_order.

template <bool Signed>
struct core_arch_ops<1u, Signed> :
    public core_arch_ops_gcc_aarch64_base
{
    using storage_type = typename storage_traits<1u>::type;

    static constexpr size_t storage_size = 1u;
    static constexpr size_t storage_alignment = 1u;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        if (has_release(order))
        {
            __asm__ __volatile__(
                "stlrb %w[value], %[storage]\n\t"
                : [storage] "=Q" (storage)
                : [value] "r" (v)
                : "memory");
        }
        else
        {
            storage = v;
        }
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v;
        if (has_acquire(order))
        {
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_RCPC)
            if (order == memory_order::consume || order == memory_order::acquire)
            {
                __asm__ __volatile__(
                    "ldaprb %w[value], %[storage]\n\t"
                    : [value] "=r" (v)
                    : [storage] "Q" (storage)
                    : "memory");
            }
            else
#endif
            {
                __asm__ __volatile__(
                    "ldarb %w[value], %[storage]\n\t"
                    : [value] "=r" (v)
                    : [storage] "Q" (storage)
                    : "memory");
            }
        }
        else
        {
            v = storage;
        }
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "swp" ld_mo st_mo "b %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrb %w[original], %[storage]\n\t" \
            "st" st_mo "xrb %w[tmp], %w[value], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "r" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        original = expected;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "cas" ld_mo st_mo "b %w[original], %w[desired], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "+r" (original) \
            : [desired] "r" (desired) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
        bool success = original == expected;
#else
        // Boost zero extends expected inside of the asm block, which writes to an input operand
        const uint32_t expected_zext = expected;
        bool success;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "mov %w[success], #0\n\t" \
            "ld" ld_mo "xrb %w[original], %[storage]\n\t" \
            "cmp %w[original], %w[expected]\n\t" \
            "b.ne 1f\n\t" \
            "st" st_mo "xrb %w[success], %w[desired], %[storage]\n\t" \
            "eor %w[success], %w[success], #1\n\t" \
            "1:\n\t" \
            : [success] "=&r" (success), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [desired] "r" (desired), [expected] "r" (expected_zext) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#endif
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        original = expected;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "cas" ld_mo st_mo "b %w[original], %w[desired], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "+r" (original) \
            : [desired] "r" (desired) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
        bool success = original == expected;
#else
        // Boost zero extends expected inside of the asm block, which writes to an input operand
        const uint32_t expected_zext = expected;
        bool success;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrb %w[original], %[storage]\n\t" \
            "cmp %w[original], %w[expected]\n\t" \
            "b.ne 2f\n\t" \
            "st" st_mo "xrb %w[success], %w[desired], %[storage]\n\t" \
            "cbnz %w[success], 1b\n\t" \
            "2:\n\t" \
            "cset %w[success], eq\n\t" \
            : [success] "=&r" (success), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [desired] "r" (desired), [expected] "r" (expected_zext) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#endif
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldadd" ld_mo st_mo "b %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrb %w[original], %[storage]\n\t" \
            "add %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrb %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Ir" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        v = static_cast<storage_type>(-v);

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldadd" ld_mo st_mo "b %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");

#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrb %w[original], %[storage]\n\t" \
            "sub %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrb %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Ir" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        v = static_cast<storage_type>(~v);

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldclr" ld_mo st_mo "b %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrb %w[original], %[storage]\n\t" \
            "and %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrb %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldset" ld_mo st_mo "b %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrb %w[original], %[storage]\n\t" \
            "orr %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrb %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldeor" ld_mo st_mo "b %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrb %w[original], %[storage]\n\t" \
            "eor %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrb %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!exchange(storage, static_cast<storage_type>(1), order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        store(storage, static_cast<storage_type>(0), order);
    }
};

template <bool Signed>
struct core_arch_ops<2u, Signed> :
    public core_arch_ops_gcc_aarch64_base
{
    using storage_type = typename storage_traits<2u>::type;

    static constexpr size_t storage_size = 2u;
    static constexpr size_t storage_alignment = 2u;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        if (has_release(order))
        {
            __asm__ __volatile__(
                "stlrh %w[value], %[storage]\n\t"
                : [storage] "=Q" (storage)
                : [value] "r" (v)
                : "memory");
        }
        else
        {
            storage = v;
        }
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v;
        if (has_acquire(order))
        {
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_RCPC)
            if (order == memory_order::consume || order == memory_order::acquire)
            {
                __asm__ __volatile__(
                    "ldaprh %w[value], %[storage]\n\t"
                    : [value] "=r" (v)
                    : [storage] "Q" (storage)
                    : "memory");
            }
            else
#endif
            {
                __asm__ __volatile__(
                    "ldarh %w[value], %[storage]\n\t"
                    : [value] "=r" (v)
                    : [storage] "Q" (storage)
                    : "memory");
            }
        }
        else
        {
            v = storage;
        }
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "swp" ld_mo st_mo "h %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrh %w[original], %[storage]\n\t" \
            "st" st_mo "xrh %w[tmp], %w[value], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "r" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        original = expected;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "cas" ld_mo st_mo "h %w[original], %w[desired], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "+r" (original) \
            : [desired] "r" (desired) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
        bool success = original == expected;
#else
        // Boost zero extends expected inside of the asm block, which writes to an input operand
        const uint32_t expected_zext = expected;
        bool success;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "mov %w[success], #0\n\t" \
            "ld" ld_mo "xrh %w[original], %[storage]\n\t" \
            "cmp %w[original], %w[expected]\n\t" \
            "b.ne 1f\n\t" \
            "st" st_mo "xrh %w[success], %w[desired], %[storage]\n\t" \
            "eor %w[success], %w[success], #1\n\t" \
            "1:\n\t" \
            : [success] "=&r" (success), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [desired] "r" (desired), [expected] "r" (expected_zext) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#endif
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        original = expected;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "cas" ld_mo st_mo "h %w[original], %w[desired], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "+r" (original) \
            : [desired] "r" (desired) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
        bool success = original == expected;
#else
        // Boost zero extends expected inside of the asm block, which writes to an input operand
        const uint32_t expected_zext = expected;
        bool success;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrh %w[original], %[storage]\n\t" \
            "cmp %w[original], %w[expected]\n\t" \
            "b.ne 2f\n\t" \
            "st" st_mo "xrh %w[success], %w[desired], %[storage]\n\t" \
            "cbnz %w[success], 1b\n\t" \
            "2:\n\t" \
            "cset %w[success], eq\n\t" \
            : [success] "=&r" (success), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [desired] "r" (desired), [expected] "r" (expected_zext) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#endif
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldadd" ld_mo st_mo "h %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrh %w[original], %[storage]\n\t" \
            "add %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrh %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Ir" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        v = static_cast<storage_type>(-v);

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldadd" ld_mo st_mo "h %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");

#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrh %w[original], %[storage]\n\t" \
            "sub %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrh %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Ir" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        v = static_cast<storage_type>(~v);

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldclr" ld_mo st_mo "h %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrh %w[original], %[storage]\n\t" \
            "and %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrh %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldset" ld_mo st_mo "h %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrh %w[original], %[storage]\n\t" \
            "orr %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrh %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldeor" ld_mo st_mo "h %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xrh %w[original], %[storage]\n\t" \
            "eor %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xrh %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!exchange(storage, static_cast<storage_type>(1), order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        store(storage, static_cast<storage_type>(0), order);
    }
};

template <bool Signed>
struct core_arch_ops<4u, Signed> :
    public core_arch_ops_gcc_aarch64_base
{
    using storage_type = typename storage_traits<4u>::type;

    static constexpr size_t storage_size = 4u;
    static constexpr size_t storage_alignment = 4u;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        if (has_release(order))
        {
            __asm__ __volatile__(
                "stlr %w[value], %[storage]\n\t"
                : [storage] "=Q" (storage)
                : [value] "r" (v)
                : "memory");
        }
        else
        {
            storage = v;
        }
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v;
        if (has_acquire(order))
        {
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_RCPC)
            if (order == memory_order::consume || order == memory_order::acquire)
            {
                __asm__ __volatile__(
                    "ldapr %w[value], %[storage]\n\t"
                    : [value] "=r" (v)
                    : [storage] "Q" (storage)
                    : "memory");
            }
            else
#endif
            {
                __asm__ __volatile__(
                    "ldar %w[value], %[storage]\n\t"
                    : [value] "=r" (v)
                    : [storage] "Q" (storage)
                    : "memory");
            }
        }
        else
        {
            v = storage;
        }
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "swp" ld_mo st_mo " %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %w[original], %[storage]\n\t" \
            "st" st_mo "xr %w[tmp], %w[value], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "r" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        original = expected;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "cas" ld_mo st_mo " %w[original], %w[desired], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "+r" (original) \
            : [desired] "r" (desired) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
        bool success = original == expected;
#else
        bool success;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "mov %w[success], #0\n\t" \
            "ld" ld_mo "xr %w[original], %[storage]\n\t" \
            "cmp %w[original], %w[expected]\n\t" \
            "b.ne 1f\n\t" \
            "st" st_mo "xr %w[success], %w[desired], %[storage]\n\t" \
            "eor %w[success], %w[success], #1\n\t" \
            "1:\n\t" \
            : [success] "=&r" (success), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [desired] "r" (desired), [expected] "Ir" (expected) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#endif
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        original = expected;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "cas" ld_mo st_mo " %w[original], %w[desired], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "+r" (original) \
            : [desired] "r" (desired) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
        bool success = original == expected;
#else
        bool success;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %w[original], %[storage]\n\t" \
            "cmp %w[original], %w[expected]\n\t" \
            "b.ne 2f\n\t" \
            "st" st_mo "xr %w[success], %w[desired], %[storage]\n\t" \
            "cbnz %w[success], 1b\n\t" \
            "2:\n\t" \
            "cset %w[success], eq\n\t" \
            : [success] "=&r" (success), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [desired] "r" (desired), [expected] "Ir" (expected) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#endif
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldadd" ld_mo st_mo " %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %w[original], %[storage]\n\t" \
            "add %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xr %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Ir" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        v = static_cast<storage_type>(-v);

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldadd" ld_mo st_mo " %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");

#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %w[original], %[storage]\n\t" \
            "sub %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xr %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Ir" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        v = static_cast<storage_type>(~v);

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldclr" ld_mo st_mo " %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %w[original], %[storage]\n\t" \
            "and %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xr %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldset" ld_mo st_mo " %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %w[original], %[storage]\n\t" \
            "orr %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xr %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldeor" ld_mo st_mo " %w[value], %w[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %w[original], %[storage]\n\t" \
            "eor %w[result], %w[original], %w[value]\n\t" \
            "st" st_mo "xr %w[tmp], %w[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Kr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!exchange(storage, static_cast<storage_type>(1), order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        store(storage, static_cast<storage_type>(0), order);
    }
};

template <bool Signed>
struct core_arch_ops<8u, Signed> :
    public core_arch_ops_gcc_aarch64_base
{
    using storage_type = typename storage_traits<8u>::type;

    static constexpr size_t storage_size = 8u;
    static constexpr size_t storage_alignment = 8u;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        if (has_release(order))
        {
            __asm__ __volatile__(
                "stlr %x[value], %[storage]\n\t"
                : [storage] "=Q" (storage)
                : [value] "r" (v)
                : "memory");
        }
        else
        {
            storage = v;
        }
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v;
        if (has_acquire(order))
        {
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_RCPC)
            if (order == memory_order::consume || order == memory_order::acquire)
            {
                __asm__ __volatile__(
                    "ldapr %x[value], %[storage]\n\t"
                    : [value] "=r" (v)
                    : [storage] "Q" (storage)
                    : "memory");
            }
            else
#endif
            {
                __asm__ __volatile__(
                    "ldar %x[value], %[storage]\n\t"
                    : [value] "=r" (v)
                    : [storage] "Q" (storage)
                    : "memory");
            }
        }
        else
        {
            v = storage;
        }
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "swp" ld_mo st_mo " %x[value], %x[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %x[original], %[storage]\n\t" \
            "st" st_mo "xr %w[tmp], %x[value], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "r" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        original = expected;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "cas" ld_mo st_mo " %x[original], %x[desired], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "+r" (original) \
            : [desired] "r" (desired) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
        bool success = original == expected;
#else
        bool success;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "mov %w[success], #0\n\t" \
            "ld" ld_mo "xr %x[original], %[storage]\n\t" \
            "cmp %x[original], %x[expected]\n\t" \
            "b.ne 1f\n\t" \
            "st" st_mo "xr %w[success], %x[desired], %[storage]\n\t" \
            "eor %w[success], %w[success], #1\n\t" \
            "1:\n\t" \
            : [success] "=&r" (success), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [desired] "r" (desired), [expected] "Ir" (expected) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#endif
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        original = expected;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "cas" ld_mo st_mo " %x[original], %x[desired], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "+r" (original) \
            : [desired] "r" (desired) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
        bool success = original == expected;
#else
        bool success;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %x[original], %[storage]\n\t" \
            "cmp %x[original], %x[expected]\n\t" \
            "b.ne 2f\n\t" \
            "st" st_mo "xr %w[success], %x[desired], %[storage]\n\t" \
            "cbnz %w[success], 1b\n\t" \
            "2:\n\t" \
            "cset %w[success], eq\n\t" \
            : [success] "=&r" (success), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [desired] "r" (desired), [expected] "Ir" (expected) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#endif
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldadd" ld_mo st_mo " %x[value], %x[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %x[original], %[storage]\n\t" \
            "add %x[result], %x[original], %x[value]\n\t" \
            "st" st_mo "xr %w[tmp], %x[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Ir" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        v = static_cast<storage_type>(-v);

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldadd" ld_mo st_mo " %x[value], %x[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");

#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %x[original], %[storage]\n\t" \
            "sub %x[result], %x[original], %x[value]\n\t" \
            "st" st_mo "xr %w[tmp], %x[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Ir" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
        v = static_cast<storage_type>(~v);

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldclr" ld_mo st_mo " %x[value], %x[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %x[original], %[storage]\n\t" \
            "and %x[result], %x[original], %x[value]\n\t" \
            "st" st_mo "xr %w[tmp], %x[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Lr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldset" ld_mo st_mo " %x[value], %x[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %x[original], %[storage]\n\t" \
            "orr %x[result], %x[original], %x[value]\n\t" \
            "st" st_mo "xr %w[tmp], %x[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Lr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_type original;
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "ldeor" ld_mo st_mo " %x[value], %x[original], %[storage]\n\t" \
            : [storage] "+Q" (storage), [original] "=r" (original) \
            : [value] "r" (v) \
            : "memory");
#else
        storage_type result;
        uint32_t tmp;

    #define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xr %x[original], %[storage]\n\t" \
            "eor %x[result], %x[original], %x[value]\n\t" \
            "st" st_mo "xr %w[tmp], %x[result], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [result] "=&r" (result), [storage] "+Q" (storage), [original] "=&r" (original) \
            : [value] "Lr" (v) \
            : "memory");
#endif

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original;
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!exchange(storage, static_cast<storage_type>(1), order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        store(storage, static_cast<storage_type>(0), order);
    }
};

// For 128-bit atomic operations we always have to use ldxp+stxp (optionally, with acquire/release semantics), even in load and store operations.
// ARM Architecture Reference Manual Armv8, for Armv8-A architecture profile, Section B2.2.1 "Requirements for single-copy atomicity"
// specifies that ldxp does not guarantee an atomic load, and we have to perform ldxp+stxp loop to ensure that the loaded value
// is consistent with a previous atomic store.
//
// The ldxp and stxp instructions operate on pairs of registers, meaning that each load loads two integers from memory in
// successive address order, to the first and second registers in the pair, respectively, and store similarly stores two integers.
// The order of these integers does not depend on the active endianness mode (although the byte order in the integers themselves
// obviously does depend on endianness). This means we need to account for the current endianness mode ourselves, where it matters.
//
// Unlike AArch32/A32 or ARMv7, ldxp/stxp do not require adjacent even+odd registers in the pair and accept any two different
// registers. Still, it may be more preferable to select the adjacent registers as 128-bit objects are represented by two adjacent
// registers in the ABI. Unfortunately, clang 10 and probably older doesn't seem to support allocating register pairs in the asm blocks,
// like in ARMv7. For now we use a union to convert between a pair of 64-bit elements and 128-bit storage.

template <bool Signed>
struct core_arch_ops<16u, Signed> :
    public core_arch_ops_gcc_aarch64_base
{
    using storage_type = typename storage_traits<16u>::type;

    static constexpr size_t storage_size = 16u;
    static constexpr size_t storage_alignment = 16u;
    static constexpr bool is_signed = Signed;

    // Union to convert between two 64-bit registers and a 128-bit storage
    union storage_union
    {
        storage_type as_storage;
        uint64_t as_uint64[2u];
    };

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_union original;
        storage_union value = { v };
        uint32_t tmp;

        if (has_release(order))
        {
            __asm__ __volatile__(
                "1:\n\t"
                "ldxp %x[original_0], %x[original_1], %[storage]\n\t"
                "stlxp %w[tmp], %x[value_0], %x[value_1], %[storage]\n\t"
                "cbnz %w[tmp], 1b\n\t"
                : [tmp] "=&r" (tmp), [storage] "+Q" (storage), [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u])
                : [value_0] "r" (value.as_uint64[0u]), [value_1] "r" (value.as_uint64[1u])
                : "memory");
        }
        else
        {
            __asm__ __volatile__(
                "1:\n\t"
                "ldxp %x[original_0], %x[original_1], %[storage]\n\t"
                "stxp %w[tmp], %x[value_0], %x[value_1], %[storage]\n\t"
                "cbnz %w[tmp], 1b\n\t"
                : [tmp] "=&r" (tmp), [storage] "+Q" (storage), [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u])
                : [value_0] "r" (value.as_uint64[0u]), [value_1] "r" (value.as_uint64[1u])
                : "memory");
        }
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_union v;
        uint32_t tmp;
        if (has_acquire(order))
        {
            __asm__ __volatile__(
                "1:\n\t"
                "ldaxp %x[value_0], %x[value_1], %[storage]\n\t"
                "stxp %w[tmp], %x[value_0], %x[value_1], %[storage]\n\t"
                "cbnz %w[tmp], 1b\n\t"
                : [tmp] "=&r" (tmp), [value_0] "=&r" (v.as_uint64[0u]), [value_1] "=&r" (v.as_uint64[1u])
                : [storage] "Q" (storage)
                : "memory");
        }
        else
        {
            __asm__ __volatile__(
                "1:\n\t"
                "ldxp %x[value_0], %x[value_1], %[storage]\n\t"
                "stxp %w[tmp], %x[value_0], %x[value_1], %[storage]\n\t"
                "cbnz %w[tmp], 1b\n\t"
                : [tmp] "=&r" (tmp), [value_0] "=&r" (v.as_uint64[0u]), [value_1] "=&r" (v.as_uint64[1u])
                : [storage] "Q" (storage)
                : "memory");
        }
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return v.as_storage;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_union original;
        storage_union value = { v };
        uint32_t tmp;

#define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xp %x[original_0], %x[original_1], %[storage]\n\t" \
            "st" st_mo "xp %w[tmp], %x[value_0], %x[value_1], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u]) \
            : [value_0] "r" (value.as_uint64[0u]), [value_1] "r" (value.as_uint64[1u]) \
            : "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original.as_storage;
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        // A failed stxp means that the loaded value may be torn, so there is nothing valid to return in expected yet
        return compare_exchange_strong(storage, expected, desired, success_order, failure_order);
    }

    // Boost returns the result of ldxp when the comparison fails. That value may be torn, for the reason given above, so
    // it is stored back here to verify it, the same as in load.
    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, success_order);
        storage_union original;
        storage_union e = { expected };
        storage_union d = { desired };
        storage_union result;
        uint32_t tmp;
        bool success;

#define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xp %x[original_0], %x[original_1], %[storage]\n\t" \
            "cmp %x[original_0], %x[expected_0]\n\t" \
            "ccmp %x[original_1], %x[expected_1], #0, eq\n\t" \
            "csel %x[result_0], %x[desired_0], %x[original_0], eq\n\t" \
            "csel %x[result_1], %x[desired_1], %x[original_1], eq\n\t" \
            "st" st_mo "xp %w[tmp], %x[result_0], %x[result_1], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            "cset %w[success], eq\n\t" \
            : [success] "=&r" (success), [tmp] "=&r" (tmp), [storage] "+Q" (storage), \
            [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u]), \
            [result_0] "=&r" (result.as_uint64[0u]), [result_1] "=&r" (result.as_uint64[1u]) \
            : [desired_0] "r" (d.as_uint64[0u]), [desired_1] "r" (d.as_uint64[1u]), [expected_0] "r" (e.as_uint64[0u]), [expected_1] "r" (e.as_uint64[1u]) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(success_order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN

        expected = original.as_storage;
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, (success ? success_order : failure_order));

        return success;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_union original;
        storage_union value = { v };
        storage_union result;
        uint32_t tmp;

#define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xp %x[original_0], %x[original_1], %[storage]\n\t" \
            "adds %x[result_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_LO "], %x[original_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_LO "], %x[value_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_LO "]\n\t" \
            "adc %x[result_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_HI "], %x[original_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_HI "], %x[value_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_HI "]\n\t" \
            "st" st_mo "xp %w[tmp], %x[result_0], %x[result_1], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), \
            [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u]), \
            [result_0] "=&r" (result.as_uint64[0u]), [result_1] "=&r" (result.as_uint64[1u]) \
            : [value_0] "r" (value.as_uint64[0u]), [value_1] "r" (value.as_uint64[1u]) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original.as_storage;
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_union original;
        storage_union value = { v };
        storage_union result;
        uint32_t tmp;

#define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xp %x[original_0], %x[original_1], %[storage]\n\t" \
            "subs %x[result_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_LO "], %x[original_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_LO "], %x[value_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_LO "]\n\t" \
            "sbc %x[result_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_HI "], %x[original_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_HI "], %x[value_" VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_HI "]\n\t" \
            "st" st_mo "xp %w[tmp], %x[result_0], %x[result_1], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), \
            [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u]), \
            [result_0] "=&r" (result.as_uint64[0u]), [result_1] "=&r" (result.as_uint64[1u]) \
            : [value_0] "r" (value.as_uint64[0u]), [value_1] "r" (value.as_uint64[1u]) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original.as_storage;
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_union original;
        storage_union value = { v };
        storage_union result;
        uint32_t tmp;

#define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xp %x[original_0], %x[original_1], %[storage]\n\t" \
            "and %x[result_0], %x[original_0], %x[value_0]\n\t" \
            "and %x[result_1], %x[original_1], %x[value_1]\n\t" \
            "st" st_mo "xp %w[tmp], %x[result_0], %x[result_1], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), \
            [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u]), \
            [result_0] "=&r" (result.as_uint64[0u]), [result_1] "=&r" (result.as_uint64[1u]) \
            : [value_0] "Lr" (value.as_uint64[0u]), [value_1] "Lr" (value.as_uint64[1u]) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original.as_storage;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_union original;
        storage_union value = { v };
        storage_union result;
        uint32_t tmp;

#define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xp %x[original_0], %x[original_1], %[storage]\n\t" \
            "orr %x[result_0], %x[original_0], %x[value_0]\n\t" \
            "orr %x[result_1], %x[original_1], %x[value_1]\n\t" \
            "st" st_mo "xp %w[tmp], %x[result_0], %x[result_1], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), \
            [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u]), \
            [result_0] "=&r" (result.as_uint64[0u]), [result_1] "=&r" (result.as_uint64[1u]) \
            : [value_0] "Lr" (value.as_uint64[0u]), [value_1] "Lr" (value.as_uint64[1u]) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original.as_storage;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_TSAN_RELEASE(&storage, order);
        storage_union original;
        storage_union value = { v };
        storage_union result;
        uint32_t tmp;

#define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN(ld_mo, st_mo) \
        __asm__ __volatile__( \
            "1:\n\t" \
            "ld" ld_mo "xp %x[original_0], %x[original_1], %[storage]\n\t" \
            "eor %x[result_0], %x[original_0], %x[value_0]\n\t" \
            "eor %x[result_1], %x[original_1], %x[value_1]\n\t" \
            "st" st_mo "xp %w[tmp], %x[result_0], %x[result_1], %[storage]\n\t" \
            "cbnz %w[tmp], 1b\n\t" \
            : [tmp] "=&r" (tmp), [storage] "+Q" (storage), \
            [original_0] "=&r" (original.as_uint64[0u]), [original_1] "=&r" (original.as_uint64[1u]), \
            [result_0] "=&r" (result.as_uint64[0u]), [result_1] "=&r" (result.as_uint64[1u]) \
            : [value_0] "Lr" (value.as_uint64[0u]), [value_1] "Lr" (value.as_uint64[1u]) \
            : "cc", "memory");

        VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(order)
#undef VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN
        VX_DETAIL_CPU_ATOMIC_TSAN_ACQUIRE(&storage, order);

        return original.as_storage;
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        storage_union one = {};
        one.as_uint64[0u] = 1u;
        return !!exchange(storage, one.as_storage, order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        store(storage, storage_type{}, order);
    }
};

// clang-format on

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
