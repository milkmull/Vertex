#pragma once

#include "vertex/config/assert.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/cpu/atomic/core_ops.hpp"
#include "vertex/cpu/atomic/storage.hpp"
#include "vertex/std/atomic/memory_order.hpp"

namespace vx {
namespace atomic {

namespace _priv {

//=============================================================================
// Order validation (done once here instead of in every backend)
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

// A failed compare-exchange only loads.
constexpr bool valid_failure_order(memory_order o) noexcept
{
    return valid_load_order(o);
}

template <typename T>
struct is_signed_int
{
    static constexpr bool value = traits::is_integral<T>::value && traits::is_signed<T>::value;
};

template <typename T, size_t Size>
using ops_for = cpu::_atomic_priv::core_operations<Size, is_signed_int<T>::value>;

//=============================================================================
// Derived must be a friend and provide:
//   storage_type volatile& get_storage() noexcept;
//   const storage_type volatile& get_storage() const noexcept;
//=============================================================================

template <typename Derived, typename T, size_t Size>
class atomic_facade
{
    static_assert(traits::is_trivially_copyable<T>::value, "atomic requires a trivially copyable T");

protected:

    using ops = ops_for<T, Size>;
    using storage_type = typename ops::storage_type;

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

    volatile storage_type& storage() noexcept
    {
        return static_cast<Derived&>(*this).get_storage();
    }

    const volatile storage_type& storage() const noexcept
    {
        return static_cast<const Derived&>(*this).get_storage();
    }

public:

    using value_type = T;

    static constexpr bool is_always_lock_free = ops::is_always_lock_free;

    static constexpr bool is_lock_free() const noexcept
    {
        return is_always_lock_free;
    }

    template <memory_order Order = memory_order::seq_cst>
    void store(T v) noexcept
    {
        static_assert(valid_store_order(Order), "invalid memory order for store");
        ops::template store<Order>(storage(), to_storage(v));
    }

    template <memory_order Order = memory_order::seq_cst>
    T load() const noexcept
    {
        static_assert(valid_load_order(Order), "invalid memory order for load");
        return from_storage(ops::template load<Order>(storage()));
    }

    template <memory_order Order = memory_order::seq_cst>
    T exchange(T v) noexcept
    {
        return from_storage(ops::template exchange<Order>(storage(), to_storage(v)));
    }

    template <memory_order Success = memory_order::seq_cst, memory_order Failure = memory_order::seq_cst>
    bool compare_exchange_strong(T& expected, T desired) noexcept
    {
        static_assert(valid_load_order(Failure), "invalid failure memory order");
        storage_type e = to_storage(expected);
        const bool ok = ops::template compare_exchange_strong<Success, Failure>(
            storage(), e, to_storage(desired));
        expected = from_storage(e);
        return ok;
    }

    template <memory_order Success = memory_order::seq_cst, memory_order Failure = memory_order::seq_cst>
    bool compare_exchange_weak(T& expected, T desired) noexcept
    {
        static_assert(valid_load_order(Failure), "invalid failure memory order");
        storage_type e = to_storage(expected);
        const bool ok = ops::template compare_exchange_weak<Success, Failure>(
            storage(), e, to_storage(desired));
        expected = from_storage(e);
        return ok;
    }

    operator T() const noexcept
    {
        return load();
    }
};

//=============================================================================

template <typename Derived, typename T, size_t StorageSize>
class atomic_integral_facade : public atomic_facade<Derived, T, StorageSize>
{
    using base = atomic_facade<Derived, T, StorageSize>;
    using ops = typename base::ops;
    using U = std::make_unsigned_t<T>;

    static constexpr T wrap_add(T a, T b) noexcept
    {
        return static_cast<T>(static_cast<U>(a) + static_cast<U>(b));
    }
    static constexpr T wrap_sub(T a, T b) noexcept
    {
        return static_cast<T>(static_cast<U>(a) - static_cast<U>(b));
    }

public:

    template <memory_order Order = memory_order::seq_cst>
    T fetch_add(T v) noexcept
    {
        return base::from_storage(ops::template fetch_add<Order>(this->storage(), base::to_storage(v)));
    }

    template <memory_order Order = memory_order::seq_cst>
    T fetch_sub(T v) noexcept
    {
        return base::from_storage(ops::template fetch_sub<Order>(this->storage(), base::to_storage(v)));
    }

    template <memory_order Order = memory_order::seq_cst>
    T fetch_and(T v) noexcept
    {
        return base::from_storage(ops::template fetch_and<Order>(this->storage(), base::to_storage(v)));
    }

    template <memory_order Order = memory_order::seq_cst>
    T fetch_or(T v) noexcept
    {
        return base::from_storage(ops::template fetch_or<Order>(this->storage(), base::to_storage(v)));
    }

    template <memory_order Order = memory_order::seq_cst>
    T fetch_xor(T v) noexcept
    {
        return base::from_storage(ops::template fetch_xor<Order>(this->storage(), base::to_storage(v)));
    }

    T operator++() noexcept
    {
        return wrap_add(fetch_add(T(1)), T(1));
    }

    T operator++(int) noexcept
    {
        return fetch_add(T(1));
    }

    T operator--() noexcept
    {
        return wrap_sub(fetch_sub(T(1)), T(1));
    }

    T operator--(int) noexcept
    {
        return fetch_sub(T(1));
    }

    T operator+=(T v) noexcept
    {
        return wrap_add(fetch_add(v), v);
    }

    T operator-=(T v) noexcept
    {
        return wrap_sub(fetch_sub(v), v);
    }

    T operator&=(T v) noexcept
    {
        return static_cast<T>(fetch_and(v) & v);
    }

    T operator|=(T v) noexcept
    {
        return static_cast<T>(fetch_or(v) | v);
    }

    T operator^=(T v) noexcept
    {
        return static_cast<T>(fetch_xor(v) ^ v);
    }
};

//=============================================================================

// Integers (except bool) get the arithmetic interface.
template <typename Derived, typename T, size_t S, bool = traits::is_integral<T>::value && !traits::is_same<T, bool>::value>
struct facade_select
{
    using type = atomic_facade<Derived, T, S>;
};

template <typename Derived, typename T, size_t S>
struct facade_select<Derived, T, S, true>
{
    using type = atomic_integral_facade<Derived, T, S>;
};

} // namespace _priv

//=============================================================================
// atomic<T>
//=============================================================================

template <typename T>
class atomic : public _priv::facade_select<atomic<T>, T, cpu::_atomic_priv::storage_size_of<T>::value>::type
{
    static constexpr size_t storage_size = cpu::_atomic_priv::storage_size_of<T>::value;

    using facade = typename _priv::facade_select<atomic<T>, T, storage_size>::type;
    using storage_type = typename _priv::ops_for<T, storage_size>::storage_type;

    friend class _priv::atomic_facade<atomic<T>, T, storage_size>;

    static constexpr size_t storage_alignment =
        cpu::_atomic_priv::storage_traits<storage_size>::alignment > alignof(T)
        ? cpu::_atomic_priv::storage_traits<storage_size>::alignment
        : alignof(T);

    alignas(storage_alignment) storage_type m_storage{};

    volatile storage_type& get_storage() noexcept
    {
        return m_storage;
    }

    const volatile storage_type& get_storage() const noexcept
    {
        return m_storage;
    }

public:

    atomic() noexcept = default;

    constexpr atomic(T v) noexcept
        : m_storage(facade::to_storage(v))
    {}

    atomic(const atomic&) = delete;
    atomic& operator=(const atomic&) = delete;

    T operator=(T v) noexcept
    {
        this->store(v);
        return v;
    }
};

//=============================================================================
// atomic_ref<T>
//=============================================================================

template <typename T>
class atomic_ref : public _priv::facade_select<atomic_ref<T>, T, sizeof(T)>::type
{
    static_assert(!traits::is_const<T>::value && !traits::is_volatile<T>::value, "atomic_ref<T> requires a non-cv T");

    using ops = _priv::ops_for<T, sizeof(T)>;
    using storage_type = typename ops::storage_type;

    friend class _priv::atomic_facade<atomic_ref<T>, T, sizeof(T)>;

    static constexpr bool native_size =
        sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4 || sizeof(T) == 8 || sizeof(T) == 16;

    T* m_ptr;

    volatile storage_type& get_storage() noexcept
    {
        return *reinterpret_cast<volatile storage_type*>(m_ptr);
    }

    const volatile storage_type& get_storage() const noexcept
    {
        return *reinterpret_cast<volatile const storage_type*>(m_ptr);
    }

public:

    // The referenced object must be at least this aligned (e.g. 8 for uint64_t
    // on 32-bit x86, where alignof(uint64_t) is only 4).
    static constexpr size_t required_alignment =
        native_size && cpu::_atomic_priv::storage_traits<sizeof(T)>::alignment > alignof(T)
        ? cpu::_atomic_priv::storage_traits<sizeof(T)>::alignment
        : alignof(T);

    explicit atomic_ref(T& obj) noexcept
        : m_ptr(&obj)
    {
        VX_ASSERT(reinterpret_cast<uintptr_t>(&obj) % required_alignment == 0);
    }

    atomic_ref(const atomic_ref&) noexcept = default;
    atomic_ref& operator=(const atomic_ref&) = delete;

    T operator=(T v) noexcept
    {
        this->store(v);
        return v;
    }
};

} // namespace atomic
} // namespace vx
