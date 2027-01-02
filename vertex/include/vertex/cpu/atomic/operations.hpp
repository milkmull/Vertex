#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/type_traits.hpp"
#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/cpu/atomic/_common/core_ops.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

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

    using ops = core_ops<storage_size, is_signed_int<T>::value>;
    using storage_type = typename ops::storage_type;

    static constexpr bool is_always_lock_free = ops::is_always_lock_free;

    // Sizes up to 8 are stored as an integer, larger ones as a byte buffer.
    static constexpr bool has_integer_storage = storage_size <= sizeof(uint64_t);

    // Alignment a *referenced* object must have (atomic_ref / free functions).
    static constexpr size_t required_alignment =
        storage_traits<storage_size>::alignment > alignof(T)
        ? storage_traits<storage_size>::alignment
        : alignof(T);

    static VX_FORCE_INLINE constexpr storage_type to_storage(T v) noexcept
    {
        if constexpr (traits::is_integral<T>::value && has_integer_storage &&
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

    static VX_FORCE_INLINE constexpr T from_storage(const storage_type& s) noexcept
    {
        if constexpr (traits::is_integral<T>::value && has_integer_storage &&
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

    static VX_FORCE_INLINE T load(const volatile storage_type& s, memory_order order) noexcept
    {
        VX_ASSERT(valid_load_order(order) && "invalid memory order for load");
        return from_storage(ops::load(s, order));
    }

    static VX_FORCE_INLINE void store(volatile storage_type& s, T v, memory_order order) noexcept
    {
        VX_ASSERT(valid_store_order(order) && "invalid memory order for store");
        ops::store(s, to_storage(v), order);
    }

    static VX_FORCE_INLINE T exchange(volatile storage_type& s, T v, memory_order order) noexcept
    {
        return from_storage(ops::exchange(s, to_storage(v), order));
    }

    static VX_FORCE_INLINE bool compare_exchange_strong(volatile storage_type& s, T& expected, T desired, memory_order success_order, memory_order failure_order) noexcept
    {
        VX_ASSERT(valid_load_order(failure_order) && "invalid failure memory order");
        storage_type e = to_storage(expected);
        const bool ok = ops::compare_exchange_strong(s, e, to_storage(desired), success_order, failure_order);
        expected = from_storage(e);
        return ok;
    }

    static VX_FORCE_INLINE bool compare_exchange_weak(volatile storage_type& s, T& expected, T desired, memory_order success_order, memory_order failure_order) noexcept
    {
        VX_ASSERT(valid_load_order(failure_order) && "invalid failure memory order");
        storage_type e = to_storage(expected);
        const bool ok = ops::compare_exchange_weak(s, e, to_storage(desired), success_order, failure_order);
        expected = from_storage(e);
        return ok;
    }

    // ---- integral only ----

    static VX_FORCE_INLINE T fetch_add(volatile storage_type& s, T v, memory_order order) noexcept
    {
        static_assert(is_arith_int<T>::value,
            "fetch_add"
            " requires a non-bool integral T");
        return from_storage(ops::fetch_add(s, to_storage(v), order));
    }

    static VX_FORCE_INLINE T fetch_sub(volatile storage_type& s, T v, memory_order order) noexcept
    {
        static_assert(is_arith_int<T>::value,
            "fetch_sub"
            " requires a non-bool integral T");
        return from_storage(ops::fetch_sub(s, to_storage(v), order));
    }

    static VX_FORCE_INLINE T fetch_and(volatile storage_type& s, T v, memory_order order) noexcept
    {
        static_assert(is_arith_int<T>::value,
            "fetch_and"
            " requires a non-bool integral T");
        return from_storage(ops::fetch_and(s, to_storage(v), order));
    }

    static VX_FORCE_INLINE T fetch_or(volatile storage_type& s, T v, memory_order order) noexcept
    {
        static_assert(is_arith_int<T>::value,
            "fetch_or"
            " requires a non-bool integral T");
        return from_storage(ops::fetch_or(s, to_storage(v), order));
    }

    static VX_FORCE_INLINE T fetch_xor(volatile storage_type& s, T v, memory_order order) noexcept
    {
        static_assert(is_arith_int<T>::value,
            "fetch_xor"
            " requires a non-bool integral T");
        return from_storage(ops::fetch_xor(s, to_storage(v), order));
    }
};

//=============================================================================
// Pointer -> storage view for the free functions.
// Never touches more than sizeof(T) bytes, so padded storage is rejected.
//=============================================================================

template <typename T>
struct require_mutable
{
    using type = void;
};

template <typename T>
struct require_mutable<const T>
{};

template <typename T, typename = typename require_mutable<T>::type>
VX_FORCE_INLINE volatile typename typed<T>::storage_type& as_storage(volatile T* p) noexcept
{
    static_assert(sizeof(T) == sizeof(typename typed<T>::storage_type),
        "free atomic functions need sizeof(T) to match a native atomic size; use vx::atomic::atomic<T> for padded types");
    VX_ASSERT((reinterpret_cast<uintptr_t>(p) & (typed<T>::required_alignment - 1)) == 0);
    return *reinterpret_cast<volatile typename typed<T>::storage_type*>(const_cast<T*>(p));
}

template <typename T>
VX_FORCE_INLINE const volatile typename typed<T>::storage_type& as_storage(const volatile T* p) noexcept
{
    static_assert(sizeof(T) == sizeof(typename typed<T>::storage_type), "see above");
    VX_ASSERT((reinterpret_cast<uintptr_t>(p) & (typed<T>::required_alignment - 1)) == 0);
    return *reinterpret_cast<const volatile typename typed<T>::storage_type*>(p);
}

} // namespace detail

//=============================================================================
// Public primitive API:  vx::cpu::atomic::load(&x, memory_order::acquire)
//=============================================================================

template <typename T>
VX_FORCE_INLINE T load(const volatile T* p, memory_order order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::load(detail::as_storage(p), order);
}

template <typename T>
VX_FORCE_INLINE void store(volatile T* p, detail::non_deduced<T> v, memory_order order = memory_order::seq_cst) noexcept
{
    detail::typed<T>::store(detail::as_storage(p), v, order);
}

template <typename T>
VX_FORCE_INLINE T exchange(volatile T* p, detail::non_deduced<T> v, memory_order order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::exchange(detail::as_storage(p), v, order);
}

template <typename T>
VX_FORCE_INLINE bool compare_exchange_strong(volatile T* p, T& expected, detail::non_deduced<T> desired, memory_order success_order = memory_order::seq_cst, memory_order failure_order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::compare_exchange_strong(detail::as_storage(p), expected, desired, success_order, failure_order);
}

template <typename T>
VX_FORCE_INLINE bool compare_exchange_weak(volatile T* p, T& expected, detail::non_deduced<T> desired, memory_order success_order = memory_order::seq_cst, memory_order failure_order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::compare_exchange_weak(detail::as_storage(p), expected, desired, success_order, failure_order);
}

template <typename T>
VX_FORCE_INLINE T fetch_add(volatile T* p, detail::non_deduced<T> v, memory_order order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::fetch_add(detail::as_storage(p), v, order);
}

template <typename T>
VX_FORCE_INLINE T fetch_sub(volatile T* p, detail::non_deduced<T> v, memory_order order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::fetch_sub(detail::as_storage(p), v, order);
}

template <typename T>
VX_FORCE_INLINE T fetch_and(volatile T* p, detail::non_deduced<T> v, memory_order order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::fetch_and(detail::as_storage(p), v, order);
}

template <typename T>
VX_FORCE_INLINE T fetch_or(volatile T* p, detail::non_deduced<T> v, memory_order order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::fetch_or(detail::as_storage(p), v, order);
}

template <typename T>
VX_FORCE_INLINE T fetch_xor(volatile T* p, detail::non_deduced<T> v, memory_order order = memory_order::seq_cst) noexcept
{
    return detail::typed<T>::fetch_xor(detail::as_storage(p), v, order);
}

} // namespace atomic
} // namespace cpu
} // namespace vx
