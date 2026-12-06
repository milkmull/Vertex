#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/integral_conversions.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

template <typename Base>
struct core_ops_cas_based : public Base
{
    using storage_type = typename Base::storage_type;
    static constexpr bool full_cas_based = true;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        storage_type old_val;
        non_atomic_load(storage, old_val);
        while (!Base::compare_exchange_weak(storage, old_val, old_val + v, order, memory_order::relaxed)) {}
        return old_val;
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        storage_type old_val;
        non_atomic_load(storage, old_val);
        while (!Base::compare_exchange_weak(storage, old_val, old_val - v, order, memory_order::relaxed)) {}
        return old_val;
    }

    static VX_FORCE_INLINE storage_type fetch_and(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        storage_type old_val;
        non_atomic_load(storage, old_val);
        while (!Base::compare_exchange_weak(storage, old_val, old_val & v, order, memory_order::relaxed)) {}
        return old_val;
    }

    static VX_FORCE_INLINE storage_type fetch_or(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        storage_type old_val;
        non_atomic_load(storage, old_val);
        while (!Base::compare_exchange_weak(storage, old_val, old_val | v, order, memory_order::relaxed)) {}
        return old_val;
    }

    static VX_FORCE_INLINE storage_type fetch_xor(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        storage_type old_val;
        non_atomic_load(storage, old_val);
        while (!Base::compare_exchange_weak(storage, old_val, old_val ^ v, order, memory_order::relaxed)) {}
        return old_val;
    }

    static VX_FORCE_INLINE bool test_and_set(volatile storage_type& storage, memory_order order) noexcept
    {
        return !!Base::exchange(storage, (storage_type)1, order);
    }

    static VX_FORCE_INLINE void clear(volatile storage_type& storage, memory_order order) noexcept
    {
        Base::store(storage, (storage_type)0, order);
    }
};

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
