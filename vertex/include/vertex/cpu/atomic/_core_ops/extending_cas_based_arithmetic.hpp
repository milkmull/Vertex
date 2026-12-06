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

template <typename Base, size_t Size, bool Signed>
struct extending_cas_based_arithmetic : public Base
{
    using storage_type = typename Base::storage_type;
    using emulated_storage_type = typename storage_traits<Size>::type;

    static VX_FORCE_INLINE storage_type fetch_add(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        storage_type old_val;
        detail::non_atomic_load(storage, old_val);
        storage_type new_val;

        do
        {
            new_val = integral_extend<Signed, storage_type>(static_cast<emulated_storage_type>(old_val + v));

        } while (!Base::compare_exchange_weak(storage, old_val, new_val, memory_order::relaxed, memory_order::relaxed));

        return old_val;
    }

    static VX_FORCE_INLINE storage_type fetch_sub(volatile storage_type& storage, storage_type v, memory_order order) noexcept
    {
        storage_type old_val;
        detail::non_atomic_load(storage, old_val);
        storage_type new_val;

        do
        {
            new_val = integral_extend<Signed, storage_type>(static_cast<emulated_storage_type>(old_val - v));

        } while (!Base::compare_exchange_weak(storage, old_val, new_val, memory_order::relaxed, memory_order::relaxed));

        return old_val;
    }
};

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
