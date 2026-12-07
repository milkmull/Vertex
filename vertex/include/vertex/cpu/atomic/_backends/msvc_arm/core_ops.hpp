/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2009 Helge Bahmann
 * Copyright (c) 2012 Tim Blechmann
 * Copyright (c) 2014-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/core_arch_ops_msvc_arm.hpp

#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/cpu/atomic/_common/core_arch_ops_fwd.hpp"
#include "vertex/cpu/atomic/_common/fence_arch_ops.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

extern "C" __int64 __iso_volatile_load64(const volatile __int64*);
extern "C" __int16 __iso_volatile_load16(const volatile __int16*);
extern "C" __int32 __iso_volatile_load32(const volatile __int32*);
extern "C" __int64 __iso_volatile_load64(const volatile __int64*);
extern "C" void __iso_volatile_store64(volatile __int64*, __int64);
extern "C" void __iso_volatile_store16(volatile __int16*, __int16);
extern "C" void __iso_volatile_store32(volatile __int32*, __int32);
extern "C" void __iso_volatile_store64(volatile __int64*, __int64);

#if defined(VX_COMPILER_MSVC)
    #pragma intrinsic(__iso_volatile_load64)
    #pragma intrinsic(__iso_volatile_load16)
    #pragma intrinsic(__iso_volatile_load32)
    #pragma intrinsic(__iso_volatile_load64)
    #pragma intrinsic(__iso_volatile_store64)
    #pragma intrinsic(__iso_volatile_store16)
    #pragma intrinsic(__iso_volatile_store32)
    #pragma intrinsic(__iso_volatile_store64)
#endif

#define VX_DETAIL_CPU_ATOMIC_ARM_LOAD64(p)     __iso_volatile_load64((const volatile __int64*)(p))
#define VX_DETAIL_CPU_ATOMIC_ARM_LOAD16(p)     __iso_volatile_load16((const volatile __int16*)(p))
#define VX_DETAIL_CPU_ATOMIC_ARM_LOAD32(p)     __iso_volatile_load32((const volatile __int32*)(p))
#define VX_DETAIL_CPU_ATOMIC_ARM_LOAD64(p)     __iso_volatile_load64((const volatile __int64*)(p))
#define VX_DETAIL_CPU_ATOMIC_ARM_STORE64(p, v) __iso_volatile_store64((volatile __int64*)(p), (__int64)(v))
#define VX_DETAIL_CPU_ATOMIC_ARM_STORE16(p, v) __iso_volatile_store16((volatile __int16*)(p), (__int16)(v))
#define VX_DETAIL_CPU_ATOMIC_ARM_STORE32(p, v) __iso_volatile_store32((volatile __int32*)(p), (__int32)(v))
#define VX_DETAIL_CPU_ATOMIC_ARM_STORE64(p, v) __iso_volatile_store64((volatile __int64*)(p), (__int64)(v))

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct core_arch_ops_msvc_arm_base
{
    static constexpr bool full_cas_based = false;
    static constexpr bool is_always_lock_free = true;

    static VX_FORCE_INLINE void fence_before_store(memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        if ((static_cast<unsigned int>(order) & static_cast<unsigned int>(memory_order::release)) != 0u)
        {
            fence_arch_ops::hardware_full_fence();
        }

        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }

    static VX_FORCE_INLINE void fence_after_store(memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        if (order == memory_order::seq_cst)
        {
            fence_arch_ops::hardware_full_fence();
        }

        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }

    static VX_FORCE_INLINE void fence_after_load(memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

        if ((static_cast<unsigned int>(order) & (static_cast<unsigned int>(memory_order::consume) | static_cast<unsigned int>(memory_order::acquire))) != 0u)
        {
            fence_arch_ops::hardware_full_fence();
        }

        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }

    static VX_FORCE_INLINE constexpr memory_order cas_common_order(memory_order success_order, memory_order failure_order) noexcept
    {
        // Combine order flags together and promote memory_order::consume to memory_order::acquire
        return static_cast<memory_order>(((static_cast<unsigned int>(failure_order) | static_cast<unsigned int>(success_order)) & ~static_cast<unsigned int>(memory_order::consume)) | (((static_cast<unsigned int>(failure_order) | static_cast<unsigned int>(success_order)) & static_cast<unsigned int>(memory_order::consume)) << 1u));
    }
};

template <size_t Size, bool Signed, typename Derived>
struct core_arch_ops_msvc_arm : public core_arch_ops_msvc_arm_base
{
    using storage_type = typename storage_traits<Size>::type;

    static constexpr size_t storage_size = Size;
    static constexpr size_t storage_alignment = storage_traits<Size>::alignment;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        using signed_storage_type = typename traits::make_signed<storage_type>::type;
        return Derived::fetch_add(storage, static_cast<storage_type>(-static_cast<signed_storage_type>(v)), order);
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        return Derived::compare_exchange_strong(storage, expected, desired, success_order, failure_order);
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!Derived::exchange(storage, (storage_type)1, order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        Derived::store(storage, (storage_type)0, order);
    }
};

template <bool Signed>
struct core_arch_ops<1u, Signed> : public core_arch_ops_msvc_arm<1u, Signed, core_arch_ops<1u, Signed>>
{
    using base_type = core_arch_ops_msvc_arm<1u, Signed, core_arch_ops<1u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before_store(order);
        VX_DETAIL_CPU_ATOMIC_ARM_STORE64(&storage, v);
        base_type::fence_after_store(order);
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v = VX_DETAIL_CPU_ATOMIC_ARM_LOAD64(&storage);
        base_type::fence_after_load(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        storage_type previous = expected, old_val;

        switch (base_type::cas_common_order(success_order, failure_order))
        {
            case memory_order::relaxed:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELAXED(&storage, desired, previous));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_ACQUIRE(&storage, desired, previous));
                break;
            }
            case memory_order::release:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELEASE(&storage, desired, previous));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(&storage, desired, previous));
                break;
            }
        }
        expected = old_val;

        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64(&storage, v));
                break;
            }
        }
        return v;
    }
};

template <size_t Size, bool Signed, typename Derived>
struct core_arch_ops_msvc_arm : public core_arch_ops_msvc_arm_base
{
    using storage_type = typename storage_traits<Size>::type;

    static constexpr size_t storage_size = Size;
    static constexpr size_t storage_alignment = storage_traits<Size>::alignment;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        using signed_storage_type = typename traits::make_signed<storage_type>::type;
        return Derived::fetch_add(storage, static_cast<storage_type>(-static_cast<signed_storage_type>(v)), order);
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        return Derived::compare_exchange_strong(storage, expected, desired, success_order, failure_order);
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!Derived::exchange(storage, (storage_type)1, order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        Derived::store(storage, (storage_type)0, order);
    }
};

template <bool Signed>
struct core_arch_ops<2u, Signed> : public core_arch_ops_msvc_arm<2u, Signed, core_arch_ops<2u, Signed>>
{
    using base_type = core_arch_ops_msvc_arm<2u, Signed, core_arch_ops<2u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before_store(order);
        VX_DETAIL_CPU_ATOMIC_ARM_STORE16(&storage, v);
        base_type::fence_after_store(order);
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v = VX_DETAIL_CPU_ATOMIC_ARM_LOAD16(&storage);
        base_type::fence_after_load(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD16(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE16(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        storage_type previous = expected, old_val;

        switch (base_type::cas_common_order(success_order, failure_order))
        {
            case memory_order::relaxed:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_RELAXED(&storage, desired, previous));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_ACQUIRE(&storage, desired, previous));
                break;
            }
            case memory_order::release:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16_RELEASE(&storage, desired, previous));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE16(&storage, desired, previous));
                break;
            }
        }
        expected = old_val;

        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND16(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR16(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR16(&storage, v));
                break;
            }
        }
        return v;
    }
};

template <size_t Size, bool Signed, typename Derived>
struct core_arch_ops_msvc_arm : public core_arch_ops_msvc_arm_base
{
    using storage_type = typename storage_traits<Size>::type;

    static constexpr size_t storage_size = Size;
    static constexpr size_t storage_alignment = storage_traits<Size>::alignment;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        using signed_storage_type = typename traits::make_signed<storage_type>::type;
        return Derived::fetch_add(storage, static_cast<storage_type>(-static_cast<signed_storage_type>(v)), order);
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        return Derived::compare_exchange_strong(storage, expected, desired, success_order, failure_order);
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!Derived::exchange(storage, (storage_type)1, order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        Derived::store(storage, (storage_type)0, order);
    }
};

template <bool Signed>
struct core_arch_ops<4u, Signed> : public core_arch_ops_msvc_arm<4u, Signed, core_arch_ops<4u, Signed>>
{
    using base_type = core_arch_ops_msvc_arm<4u, Signed, core_arch_ops<4u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before_store(order);
        VX_DETAIL_CPU_ATOMIC_ARM_STORE32(&storage, v);
        base_type::fence_after_store(order);
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v = VX_DETAIL_CPU_ATOMIC_ARM_LOAD32(&storage);
        base_type::fence_after_load(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        storage_type previous = expected, old_val;

        switch (base_type::cas_common_order(success_order, failure_order))
        {
            case memory_order::relaxed:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_RELAXED(&storage, desired, previous));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_ACQUIRE(&storage, desired, previous));
                break;
            }
            case memory_order::release:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32_RELEASE(&storage, desired, previous));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(&storage, desired, previous));
                break;
            }
        }
        expected = old_val;

        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32(&storage, v));
                break;
            }
        }
        return v;
    }
};

template <size_t Size, bool Signed, typename Derived>
struct core_arch_ops_msvc_arm : public core_arch_ops_msvc_arm_base
{
    using storage_type = typename storage_traits<Size>::type;

    static constexpr size_t storage_size = Size;
    static constexpr size_t storage_alignment = storage_traits<Size>::alignment;
    static constexpr bool is_signed = Signed;

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        using signed_storage_type = typename traits::make_signed<storage_type>::type;
        return Derived::fetch_add(storage, static_cast<storage_type>(-static_cast<signed_storage_type>(v)), order);
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        return Derived::compare_exchange_strong(storage, expected, desired, success_order, failure_order);
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!Derived::exchange(storage, (storage_type)1, order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        Derived::store(storage, (storage_type)0, order);
    }
};

template <bool Signed>
struct core_arch_ops<8u, Signed> : public core_arch_ops_msvc_arm<8u, Signed, core_arch_ops<8u, Signed>>
{
    using base_type = core_arch_ops_msvc_arm<8u, Signed, core_arch_ops<8u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before_store(order);
        VX_DETAIL_CPU_ATOMIC_ARM_STORE64(&storage, v);
        base_type::fence_after_store(order);
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        storage_type v = VX_DETAIL_CPU_ATOMIC_ARM_LOAD64(&storage);
        base_type::fence_after_load(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD64(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE64(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired,
        memory_order success_order,
        memory_order failure_order) noexcept
    {
        storage_type previous = expected, old_val;

        switch (base_type::cas_common_order(success_order, failure_order))
        {
            case memory_order::relaxed:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELAXED(&storage, desired, previous));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_ACQUIRE(&storage, desired, previous));
                break;
            }
            case memory_order::release:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64_RELEASE(&storage, desired, previous));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE64(&storage, desired, previous));
                break;
            }
        }
        expected = old_val;

        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND64(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR64(&storage, v));
                break;
            }
        }
        return v;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        switch (order)
        {
            case memory_order::relaxed:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_RELAXED(&storage, v));
                break;
            }
            case memory_order::consume:
            case memory_order::acquire:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_ACQUIRE(&storage, v));
                break;
            }
            case memory_order::release:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64_RELEASE(&storage, v));
                break;
            }
            case memory_order::acq_rel:
            case memory_order::seq_cst:
            default:
            {
                v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR64(&storage, v));
                break;
            }
        }
        return v;
    }
};

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx

#undef VX_DETAIL_CPU_ATOMIC_ARM_LOAD8
#undef VX_DETAIL_CPU_ATOMIC_ARM_LOAD16
#undef VX_DETAIL_CPU_ATOMIC_ARM_LOAD32
#undef VX_DETAIL_CPU_ATOMIC_ARM_LOAD64
#undef VX_DETAIL_CPU_ATOMIC_ARM_STORE8
#undef VX_DETAIL_CPU_ATOMIC_ARM_STORE16
#undef VX_DETAIL_CPU_ATOMIC_ARM_STORE32
#undef VX_DETAIL_CPU_ATOMIC_ARM_STORE64
