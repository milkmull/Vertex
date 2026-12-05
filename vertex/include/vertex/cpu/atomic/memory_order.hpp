#pragma once

namespace vx {
namespace cpu {
namespace atomic {

//=============================================================================
// memory_order
//=============================================================================

enum class memory_order : int
{
#if defined(__ATOMIC_RELAXED) && defined(__ATOMIC_CONSUME) && defined(__ATOMIC_ACQUIRE) && \
    defined(__ATOMIC_RELEASE) && defined(__ATOMIC_ACQ_REL) && defined(__ATOMIC_SEQ_CST)

    relaxed = __ATOMIC_RELAXED,
    consume = __ATOMIC_CONSUME,
    acquire = __ATOMIC_ACQUIRE,
    release = __ATOMIC_RELEASE,
    acq_rel = __ATOMIC_ACQ_REL,
    seq_cst = __ATOMIC_SEQ_CST

#else

    relaxed = 0,
    consume = 1,
    acquire = 2,
    release = 3,
    acq_rel = 4,
    seq_cst = 5

#endif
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

// consume is not usefully implemented by any major compiler, which promote it to acquire
// anyway. Doing it explicitly keeps the behavior predictable on every backend.
constexpr memory_order promote_consume(memory_order order) noexcept
{
    return order == memory_order::consume ? memory_order::acquire : order;
}


} // namespace atomic
} // namespace cpu
} // namespace vx
