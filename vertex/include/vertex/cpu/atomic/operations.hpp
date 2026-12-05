#pragma once

#include "vertex/config/assert.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/cpu/atomic/_core_ops/core_ops.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace _priv {

//=============================================================================
// Order validation
//=============================================================================

constexpr bool valid_store_order(memory_order o) noexcept
{
    return o == memory_order::relaxed || o == memory_order::release || o == memory_order::seq_cst;
}

constexpr bool valid_load_order(memory_order o) noexcept
{
    return o == memory_order::relaxed || o == memory_order::consume ||
        o == memory_order::acquire || o == memory_order::seq_cst;
}

template <typename T>
struct identity
{
    using type = T;
};

template <typename T>
using non_deduced = typename identity<T>::type;

template <typename T>
struct is_signed_int
{
    static constexpr bool value = traits::is_integral<T>::value && traits::is_signed<T>::value;
};

template <typename T>
struct is_arith_int
{
    static constexpr bool value = traits::is_integral<T>::value && !traits::is_same<T, bool>::value;
};

//=============================================================================
// typed<T>: T <-> storage conversion + order checks, operating on storage refs.
// atomic<T> uses this directly (it owns possibly padded storage);
// the pointer based free functions below wrap it.
//=============================================================================

template <typename T>
struct typed
{
    static_assert(sizeof(T) > 0, "atomic operations require a complete type");
    static_assert(traits::is_trivially_copyable<T>::value, "atomic operations require a trivially copyable T");
    static_assert(!traits::is_const<T>::value && !traits::is_volatile<T>::value, "T must be non-cv");

    static constexpr size_t storage_size = storage_size_of<T>::value;

    using ops = core_operations<storage_size, is_signed_int<T>::value>;
    using storage_type = typename ops::storage_type;

    static constexpr bool is_always_lock_free = ops::is_always_lock_free;

    // Alignment a *referenced* object must have (atomic_ref / free functions).
    static constexpr size_t required_alignment =
        storage_traits<storage_size>::alignment > alignof(T)
        ? storage_traits<storage_size>::alignment
        : alignof(T);

    static constexpr storage_type to_storage(T v) noexcept
    {
        if constexpr (traits::is_integral<T>::value && traits::is_integral<storage_type>::value &&
            sizeof(T) == sizeof(storage_type))
        {
            return static_cast<storage_type>(v);
        }
        else
        {
            storage_type s{}; // zero padding bytes
            mem::copy(&s, &v, sizeof(T));
            return s;
        }
    }

    static constexpr T from_storage(const storage_type& s) noexcept
    {
        if constexpr (traits::is_integral<T>::value && traits::is_integral<storage_type>::value &&
            sizeof(T) == sizeof(storage_type))
        {
            return static_cast<T>(s);
        }
        else
        {
            T v{};
            mem::copy(&v, &s, sizeof(T));
            return v;
        }
    }

    // ---- core ----

    template <memory_order Order>
    static T load(const volatile storage_type& s) noexcept
    {
        static_assert(valid_load_order(Order), "invalid memory order for load");
        return from_storage(ops::template load<Order>(s));
    }

    template <memory_order Order>
    static void store(volatile storage_type& s, T v) noexcept
    {
        static_assert(valid_store_order(Order), "invalid memory order for store");
        ops::template store<Order>(s, to_storage(v));
    }

    template <memory_order Order>
    static T exchange(volatile storage_type& s, T v) noexcept
    {
        return from_storage(ops::template exchange<Order>(s, to_storage(v)));
    }

    template <memory_order Success, memory_order Failure>
    static bool compare_exchange_strong(volatile storage_type& s, T& expected, T desired) noexcept
    {
        static_assert(valid_load_order(Failure), "invalid failure memory order");
        storage_type e = to_storage(expected);
        const bool ok = ops::template compare_exchange_strong<Success, Failure>(s, e, to_storage(desired));
        expected = from_storage(e);
        return ok;
    }

    template <memory_order Success, memory_order Failure>
    static bool compare_exchange_weak(volatile storage_type& s, T& expected, T desired) noexcept
    {
        static_assert(valid_load_order(Failure), "invalid failure memory order");
        storage_type e = to_storage(expected);
        const bool ok = ops::template compare_exchange_weak<Success, Failure>(s, e, to_storage(desired));
        expected = from_storage(e);
        return ok;
    }

    // ---- integral only ----

#define VX_PRIV_ATOMIC_RMW(name) \
    template <memory_order Order> \
    static T name(volatile storage_type& s, T v) noexcept \
    { \
        static_assert(is_arith_int<T>::value, #name " requires a non-bool integral T"); \
        return from_storage(ops::template name<Order>(s, to_storage(v))); \
    }

    VX_PRIV_ATOMIC_RMW(fetch_add)
    VX_PRIV_ATOMIC_RMW(fetch_sub)
    VX_PRIV_ATOMIC_RMW(fetch_and)
    VX_PRIV_ATOMIC_RMW(fetch_or)
    VX_PRIV_ATOMIC_RMW(fetch_xor)

#undef VX_PRIV_ATOMIC_RMW
};

//=============================================================================
// Pointer -> storage view for the free functions.
// Never touches more than sizeof(T) bytes, so padded storage is rejected.
//=============================================================================

template <typename T>
VX_FORCE_INLINE volatile typename typed<T>::storage_type& as_storage(volatile T* p) noexcept
{
    static_assert(sizeof(T) == typed<T>::storage_size,
        "free atomic functions need sizeof(T) to match a native atomic size; use vx::atomic::atomic<T> for padded types");
    VX_ASSERT((reinterpret_cast<uintptr_t>(p) & (typed<T>::required_alignment - 1)) == 0);
    return *reinterpret_cast<volatile typename typed<T>::storage_type*>(const_cast<T*>(p));
}

template <typename T>
VX_FORCE_INLINE const volatile typename typed<T>::storage_type& as_storage(const volatile T* p) noexcept
{
    static_assert(sizeof(T) == typed<T>::storage_size, "see above");
    VX_ASSERT((reinterpret_cast<uintptr_t>(p) & (typed<T>::required_alignment - 1)) == 0);
    return *reinterpret_cast<const volatile typename typed<T>::storage_type*>(p);
}

} // namespace _priv

//=============================================================================
// Public primitive API:  vx::cpu::atomic::load<memory_order::acquire>(&x)
//=============================================================================

template <memory_order Order = memory_order::seq_cst, typename T>
VX_FORCE_INLINE T load(const volatile T* p) noexcept
{
    return _priv::typed<T>::template load<Order>(_priv::as_storage(p));
}

template <memory_order Order = memory_order::seq_cst, typename T>
VX_FORCE_INLINE void store(volatile T* p, _priv::non_deduced<T> v) noexcept
{
    _priv::typed<T>::template store<Order>(_priv::as_storage(p), v);
}

template <memory_order Order = memory_order::seq_cst, typename T>
VX_FORCE_INLINE T exchange(volatile T* p, _priv::non_deduced<T> v) noexcept
{
    return _priv::typed<T>::template exchange<Order>(_priv::as_storage(p), v);
}

template <memory_order Success = memory_order::seq_cst, memory_order Failure = memory_order::seq_cst, typename T>
VX_FORCE_INLINE bool compare_exchange_strong(volatile T* p, T& expected, _priv::non_deduced<T> desired) noexcept
{
    return _priv::typed<T>::template compare_exchange_strong<Success, Failure>(_priv::as_storage(p), expected, desired);
}

template <memory_order Success = memory_order::seq_cst, memory_order Failure = memory_order::seq_cst, typename T>
VX_FORCE_INLINE bool compare_exchange_weak(volatile T* p, T& expected, _priv::non_deduced<T> desired) noexcept
{
    return _priv::typed<T>::template compare_exchange_weak<Success, Failure>(_priv::as_storage(p), expected, desired);
}

#define VX_PRIV_ATOMIC_FREE_RMW(name) \
    template <memory_order Order = memory_order::seq_cst, typename T> \
    VX_FORCE_INLINE T name(volatile T* p, _priv::non_deduced<T> v) noexcept \
    { \
        return _priv::typed<T>::template name<Order>(_priv::as_storage(p), v); \
    }

VX_PRIV_ATOMIC_FREE_RMW(fetch_add)
VX_PRIV_ATOMIC_FREE_RMW(fetch_sub)
VX_PRIV_ATOMIC_FREE_RMW(fetch_and)
VX_PRIV_ATOMIC_FREE_RMW(fetch_or)
VX_PRIV_ATOMIC_FREE_RMW(fetch_xor)

#undef VX_PRIV_ATOMIC_FREE_RMW

} // namespace atomic
} // namespace cpu
} // namespace vx
