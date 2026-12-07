/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2009 Helge Bahmann
 * Copyright (c) 2012 Tim Blechmann
 * Copyright (c) 2014-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/core_ops_windows.hpp

#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/cpu/atomic/_common/core_ops_fwd.hpp"
#include "vertex/cpu/atomic/_common/extending_cas_based_arithmetic.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct core_ops_windows_base
{
    static constexpr bool full_cas_based = false;
    static constexpr bool is_always_lock_free = true;

    static VX_FORCE_INLINE void fence_before(memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }

    static VX_FORCE_INLINE void fence_after(memory_order order) noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }
};

template <size_t Size, size_t Alignment, typename Derived>
struct core_ops_windows : public core_ops_windows_base
{
    using storage_type = typename storage_traits<Size>::type;

    static constexpr size_t storage_size = Size;
    static constexpr size_t storage_alignment = storage_traits<Size>::alignment;
    static constexpr bool is_signed = traits::is_signed<storage_type>::value;

    static VX_FORCE_INLINE void store(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        Derived::exchange(storage, v, order);
    }

    static VX_FORCE_INLINE storage_type load(const volatile storage_type& storage, memory_order order) noexcept
    {
        return Derived::fetch_add(const_cast<volatile storage_type&>(storage), static_cast<storage_type>(0), order);
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        using signed_storeage_type = typename traits::make_signed<storage_type>::type;
        return Derived::fetch_add(storage, static_cast<storage_type>(-static_cast<signed_storeage_type>(v)), order);
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        return Derived::compare_exchange_strong(storage, expected, desired, success_order, failure_order);
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!Derived::exchange(storage, static_cast<storage_type>(1), order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        store(storage, static_cast<storage_type>(0), order);
    }
};

template <bool Signed>
struct core_ops<4u, Signed> : public core_ops_windows<4u, 4u, core_ops<4u, Signed>>
{
    using base_type = core_ops_windows<4u, 4u, core_ops<4u, Signed>>;
    using storage_type = typename base_type::storage_type;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);
        v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE_ADD32(&storage, v));
        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE storage_type exchange(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        base_type::fence_before(order);
        v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_EXCHANGE32(&storage, v));
        base_type::fence_after(order);
        return v;
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& storage, storage_type& expected, storage_type desired, memory_order success_order, memory_order failure_order) noexcept
    {
        storage_type previous = expected;
        base_type::fence_before(success_order);
        storage_type old_val = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_COMPARE_EXCHANGE32(&storage, desired, previous));
        expected = old_val;
        // The success_order and failure_order fences are the same anyway
        base_type::fence_after(success_order);
        return (previous == old_val);
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
#if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32)

        base_type::fence_before(order);
        v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_AND32(&storage, v));
        base_type::fence_after(order);
        return v;

#else

        storage_type res = storage;
        while (!compare_exchange_strong(storage, res, res & v, order, memory_order::relaxed)) {}
        return res;

#endif
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
#if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32)

        base_type::fence_before(order);
        v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_OR32(&storage, v));
        base_type::fence_after(order);
        return v;

#else

        storage_type res = storage;
        while (!compare_exchange_strong(storage, res, res | v, order, memory_order::relaxed)) {}
        return res;

#endif
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
#if defined(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32)

        base_type::fence_before(order);
        v = static_cast<storage_type>(VX_DETAIL_CPU_ATOMIC_INTERLOCKED_XOR32(&storage, v));
        base_type::fence_after(order);
        return v;

#else

        storage_type res = storage;
        while (!compare_exchange_strong(storage, res, res ^ v, order, memory_order::relaxed)) {}
        return res;

#endif
    }
};

template <bool Signed>
struct core_ops<1u, Signed> : public extending_cas_based_arithmetic<core_ops<4u, Signed>, 1u, Signed>
{
};

template <bool Signed>
struct core_ops<2u, Signed> : public extending_cas_based_arithmetic<core_ops<4u, Signed>, 2u, Signed>
{
};

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
