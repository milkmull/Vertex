/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2014, 2020 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/core_ops_gcc_atomic.hpp

#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/compiler.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/cpu/atomic/_common/core_ops_fwd.hpp"
#include "vertex/cpu/atomic/_common/extending_cas_based_arithmetic.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

#if VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_1 < VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 || \
    VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 < VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 || \
    VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 < VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8

    // There are platforms where we need to use larger storage types
    #include "vertex/config/type_sizes.hpp"
    #include "vertex/cpu/atomic/_common/extending_cas_based_arithmetic.hpp"

#endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

template <size_t Size, bool Signed>
struct core_ops_gcc_atomic
{
    using storage_type = typename storage_traits<Size>::type;

    static constexpr size_t storage_size = Size;
    static constexpr size_t storage_alignment = storage_traits<Size>::alignment;

    static constexpr bool is_signed = Signed;
    static constexpr bool full_cas_based = false;

    // Note: In the current implementation, core_ops_gcc_atomic are used only when the particularly sized __atomic
    // intrinsics are always lock-free (i.e. the corresponding LOCK_FREE macro is 2). Therefore it is safe to
    // always set is_always_lock_free to true here.
    static constexpr bool is_always_lock_free = true;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
#if defined(VX_COMPILER_GNUC) && VX_COMPILER_GNUC < VX_VERSION_NUMBER(10, 1, 0) && (defined(__x86_64__) || defined(__i386__))

        // gcc up to 10.1 generates mov + mfence for seq_cst stores, which is slower than xchg
        if (order != memory_order_seq_cst)
        {
            __atomic_store_n(&storage, v, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
        }
        else
        {
            __atomic_exchange_n(&storage, v, __ATOMIC_SEQ_CST);
        }

#else

        __atomic_store_n(&storage, v, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));

#endif
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_RCPC) && \
    !((defined(VX_COMPILER_GNUC) && VX_COMPILER_GNUC >= VX_VERSION_NUMBER(13, 1, 0)) || \
        (defined(VX_COMPILER_CLANG) && VX_COMPILER_CLANG >= VX_VERSION_NUMBER(16, 0, 0)))

        // At least gcc 9.3 and clang 10 do not generate relaxed ldapr instructions that are available in ARMv8.3-RCPC extension.
        // https://gcc.gnu.org/bugzilla/show_bug.cgi?id=95751
        // This was fixed in gcc 13.1 and clang 16.
        //using core_arch_operations = atomics::detail::core_arch_operations<storage_size, is_signed, is_interprocess>;
        //return core_arch_operations::load(storage, order);

    #error "vertex/cpu/atomic/windows/core_ops.hpp: not supported"

#else

        return __atomic_load_n(&storage, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));

#endif
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return __atomic_fetch_add(&storage, v, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return __atomic_fetch_sub(&storage, v, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return __atomic_exchange_n(&storage, v, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        return __atomic_compare_exchange_n(
            &storage, &expected, desired, false,
            VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(success_order),
            VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(failure_order));
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        return __atomic_compare_exchange_n(
            &storage, &expected, desired, true,
            VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(success_order),
            VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(failure_order));
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return __atomic_fetch_and(&storage, v, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return __atomic_fetch_or(&storage, v, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        return __atomic_fetch_xor(&storage, v, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return __atomic_test_and_set(&storage, VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        __atomic_clear(const_cast<storage_type*>(&storage), VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }
};

// Only enable __atomic* intrinsics when the corresponding GCC_ATOMIC lock-free macro gives the same or better
// guarantee than the public one. Otherwise leave core_ops unspecialized so core_arch_operations is used.

#if VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64 > 0

    #if VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64

template <bool Signed>
struct core_ops<8u, Signed> : public core_ops_gcc_atomic<8u, Signed>
{
};

    #endif

#endif // LOCK_FREE_8

#if VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32 > 0

    #if VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32

template <bool Signed>
struct core_ops<4u, Signed> : public core_ops_gcc_atomic<4u, Signed>
{
};

    #elif VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32

template <bool Signed>
struct core_ops<4u, Signed> : public extending_cas_based_arithmetic<core_ops_gcc_atomic<8u, Signed>, 4u, Signed>
{
};

    #endif

#endif // LOCK_FREE_4 > 0

#if VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16 > 0

    #if VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16

template <bool Signed>
struct core_ops<2u, Signed> : public core_ops_gcc_atomic<2u, Signed>
{
};

    #elif VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16

template <bool Signed>
struct core_ops<2u, Signed> : public extending_cas_based_arithmetic<core_ops_gcc_atomic<4u, Signed>, 2u, Signed>
{
};

    #elif VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16

template <bool Signed>
struct core_ops<2u, Signed> : public extending_cas_based_arithmetic<core_ops_gcc_atomic<8u, Signed>, 2u, Signed>
{
};

    #endif

#endif // LOCK_FREE_2 > 0

#if VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8 > 0

    #if VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_1 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8

template <bool Signed>
struct core_ops<1u, Signed> : public core_ops_gcc_atomic<1u, Signed>
{
};

    #elif VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8

template <bool Signed>
struct core_ops<1u, Signed> : public extending_cas_based_arithmetic<core_ops_gcc_atomic<2u, Signed>, 1u, Signed>
{
};

    #elif VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8

template <bool Signed>
struct core_ops<1u, Signed> : public extending_cas_based_arithmetic<core_ops_gcc_atomic<4u, Signed>, 1u, Signed>
{
};

    #elif VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8

template <bool Signed>
struct core_ops<1u, Signed> : public extending_cas_based_arithmetic<core_ops_gcc_atomic<8u, Signed>, 1u, Signed>
{
};

    #endif

#endif // LOCK_FREE_1 > 0

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
