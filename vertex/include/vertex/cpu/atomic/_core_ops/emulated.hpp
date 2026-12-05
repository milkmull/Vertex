#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_emulation/lock_pool.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

#if !defined(VX_ATOMIC_LOCK_FREE_ONLY)

// Use the integer storage type when the requested alignment allows it, so
// arithmetic and bitwise ops work. Otherwise fall back to a byte buffer with
// the weaker alignment (needed for atomic_ref-style use on under-aligned data).
template <size_t Size, size_t Alignment, bool = (Alignment >= storage_traits<Size>::native_alignment)>
struct core_ops_emulated_base
{
    using storage_type = typename storage_traits<Size>::type;
};

template <size_t Size, size_t Alignment>
struct core_ops_emulated_base<Size, Alignment, false>
{
    using storage_type = buffer_storage<Size, Alignment>;
};

// Lock pool based implementation of the core atomic operations.
// The memory_order arguments are ignored: the lock gives full ordering.
template <size_t Size, size_t Alignment, bool Signed>
struct core_ops_emulated : core_ops_emulated_base<Size, Alignment>
{
    using storage_type = typename core_ops_emulated_base<Size, Alignment>::storage_type;

    static constexpr size_t storage_size = Size;
    static constexpr size_t storage_alignment =
        Alignment >= storage_traits<Size>::alignment
        ? storage_traits<Size>::alignment
        : Alignment;

    static constexpr bool is_signed = Signed;
    static constexpr bool full_cas_based = false;
    static constexpr bool is_always_lock_free = false;

    template <memory_order Order>
    static void store(volatile storage_type& storage, storage_type v) noexcept
    {
        lock_pool::scoped_lock lock(&storage);
        const_cast<storage_type&>(storage) = v;
    }

    template <memory_order Order>
    static storage_type load(volatile const storage_type& storage) noexcept
    {
        lock_pool::scoped_lock lock(&storage);
        return const_cast<const storage_type&>(storage);
    }

    template <memory_order Order>
    static storage_type exchange(volatile storage_type& storage, storage_type v) noexcept
    {
        storage_type& s = const_cast<storage_type&>(storage);
        lock_pool::scoped_lock lock(&storage);
        storage_type old_val = s;
        s = v;
        return old_val;
    }

    template <memory_order Success, memory_order Failure>
    static bool compare_exchange_strong(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired) noexcept
    {
        storage_type& s = const_cast<storage_type&>(storage);
        lock_pool::scoped_lock lock(&storage); // lock only the atomic, never `expected`
        storage_type old_val = s;
        const bool res = (old_val == expected);
        if (res)
        {
            s = desired;
        }
        expected = old_val;
        return res;
    }

    template <memory_order Success, memory_order Failure>
    static bool compare_exchange_weak(
        volatile storage_type& storage,
        storage_type& expected,
        storage_type desired) noexcept
    {
        // Never fails spuriously under a lock.
        return compare_exchange_strong<Success, Failure>(storage, expected, desired);
    }

    template <memory_order Order>
    static storage_type fetch_add(volatile storage_type& storage, storage_type v) noexcept
    {
        storage_type& s = const_cast<storage_type&>(storage);
        lock_pool::scoped_lock lock(&storage);
        storage_type old_val = s;
        s += v;
        return old_val;
    }

    template <memory_order Order>
    static storage_type fetch_sub(volatile storage_type& storage, storage_type v) noexcept
    {
        storage_type& s = const_cast<storage_type&>(storage);
        lock_pool::scoped_lock lock(&storage);
        storage_type old_val = s;
        s -= v;
        return old_val;
    }

    template <memory_order Order>
    static storage_type fetch_and(volatile storage_type& storage, storage_type v) noexcept
    {
        storage_type& s = const_cast<storage_type&>(storage);
        lock_pool::scoped_lock lock(&storage);
        storage_type old_val = s;
        s &= v;
        return old_val;
    }

    template <memory_order Order>
    static storage_type fetch_or(volatile storage_type& storage, storage_type v) noexcept
    {
        storage_type& s = const_cast<storage_type&>(storage);
        lock_pool::scoped_lock lock(&storage);
        storage_type old_val = s;
        s |= v;
        return old_val;
    }

    template <memory_order Order>
    static storage_type fetch_xor(volatile storage_type& storage, storage_type v) noexcept
    {
        storage_type& s = const_cast<storage_type&>(storage);
        lock_pool::scoped_lock lock(&storage);
        storage_type old_val = s;
        s ^= v;
        return old_val;
    }

    template <memory_order Order>
    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage) noexcept
    {
        return !!exchange<Order>(storage, static_cast<storage_type>(1));
    }

    template <memory_order Order>
    static VX_FORCE_INLINE void clear(volatile storage_type& storage) noexcept
    {
        store<Order>(storage, static_cast<storage_type>(0));
    }
};

#endif // !defined(VX_ATOMIC_LOCK_FREE_ONLY)

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
