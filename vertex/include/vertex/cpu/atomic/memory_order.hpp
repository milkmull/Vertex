#pragma once

#include "vertex/cpu/atomic/_config/platform.hpp"

namespace vx {
namespace cpu {
namespace atomic {

//=============================================================================
// memory_order
//=============================================================================

enum class memory_order : int
{
    relaxed = VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_RELAXED,
    consume = VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_CONSUME,
    acquire = VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_ACQUIRE,
    release = VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_RELEASE,
    acq_rel = VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_ACQ_REL,
    seq_cst = VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_SEQ_CST
};

//=============================================================================
// Helpers
//=============================================================================

// Convert to the integer the __atomic_* builtins expect.
constexpr int to_builtin_order(memory_order order) noexcept
{
    return static_cast<int>(order);
}

// Orders that make sense for a plain load / store.
constexpr bool is_valid_load_order(memory_order order) noexcept
{
    return order == memory_order::relaxed || order == memory_order::consume || order == memory_order::acquire ||
        order == memory_order::seq_cst;
}

constexpr bool is_valid_store_order(memory_order order) noexcept
{
    return order == memory_order::relaxed || order == memory_order::release || order == memory_order::seq_cst;
}

// The failure order of a compare-exchange cannot be a release order.
constexpr bool is_valid_failure_order(memory_order order) noexcept
{
    return is_valid_load_order(order);
}

// Whether an order includes acquire or release semantics. The values are not bit flags, unlike in
// Boost, so they can't be tested with a mask.
constexpr bool has_acquire(memory_order order) noexcept
{
    return order == memory_order::consume || order == memory_order::acquire || order == memory_order::acq_rel ||
        order == memory_order::seq_cst;
}

constexpr bool has_release(memory_order order) noexcept
{
    return order == memory_order::release || order == memory_order::acq_rel || order == memory_order::seq_cst;
}

// consume is not usefully implemented by any major compiler, which promote it to acquire
// anyway. Doing it explicitly keeps the behavior predictable on every backend.
constexpr memory_order promote_consume(memory_order order) noexcept
{
    return order == memory_order::consume ? memory_order::acquire : order;
}

} // namespace atomic
} // namespace cpu
} // namespace vx
