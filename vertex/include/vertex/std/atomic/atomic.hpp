#pragma once

#include "vertex/config/assert.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/cpu/atomic/operations.hpp"
#include "vertex/std/atomic/memory_order.hpp"

namespace vx {
namespace atomic {
namespace _priv {

//=============================================================================
// Shorthand for the middle layer (order checks and T <-> storage live there)
//=============================================================================

template <typename T>
using impl_for = cpu::atomic::_priv::typed<T>;

//=============================================================================
// Lets the bases reach the private get_storage() of the final class.
// The final class must declare:  friend struct _priv::storage_access;
// and provide get_storage():
//   atomic     : volatile storage_type& get_storage() noexcept;
//                const volatile storage_type& get_storage() const noexcept;
//   atomic_ref : volatile storage_type& get_storage() const noexcept;
//=============================================================================

struct storage_access
{
    template <typename D>
    static auto get(D& d) noexcept -> decltype(d.get_storage())
    {
        return d.get_storage();
    }
};

//=============================================================================
// atomic_base: operations that are const for both owners and references
//=============================================================================

template <typename Derived, typename T>
class atomic_base
{
protected:

    using impl = impl_for<T>;
    using storage_type = typename impl::storage_type;

public:

    using value_type = T;

    static constexpr bool is_always_lock_free = impl::is_always_lock_free;

    static constexpr bool is_lock_free() noexcept
    {
        return is_always_lock_free;
    }

    template <memory_order Order = memory_order::seq_cst>
    T load() const noexcept
    {
        return impl::template load<Order>(storage_access::get(static_cast<const Derived&>(*this)));
    }

    operator T() const noexcept
    {
        return load();
    }
};

//=============================================================================
// Mutating operations.
// IsRef == false : owner, members are non-const.
// IsRef == true  : reference, members are const (the reference is const, the
//                  referenced object is not).
//=============================================================================

template <typename Derived, typename T, bool IsRef>
class mutators;

template <typename Derived, typename T>
class mutators<Derived, T, false> : public atomic_base<Derived, T>
{
    using base = atomic_base<Derived, T>;
    using impl = typename base::impl;

public:

    template <memory_order Order = memory_order::seq_cst>
    void store(T v) noexcept
    {
        impl::template store<Order>(storage_access::get(static_cast<Derived&>(*this)), v);
    }

    template <memory_order Order = memory_order::seq_cst>
    T exchange(T v) noexcept
    {
        return impl::template exchange<Order>(storage_access::get(static_cast<Derived&>(*this)), v);
    }

    template <memory_order Success = memory_order::seq_cst, memory_order Failure = memory_order::seq_cst>
    bool compare_exchange_strong(T& expected, T desired) noexcept
    {
        return impl::template compare_exchange_strong<Success, Failure>(
            storage_access::get(static_cast<Derived&>(*this)), expected, desired);
    }

    template <memory_order Success = memory_order::seq_cst, memory_order Failure = memory_order::seq_cst>
    bool compare_exchange_weak(T& expected, T desired) noexcept
    {
        return impl::template compare_exchange_weak<Success, Failure>(
            storage_access::get(static_cast<Derived&>(*this)), expected, desired);
    }
};

template <typename Derived, typename T>
class mutators<Derived, T, true> : public atomic_base<Derived, T>
{
    using base = atomic_base<Derived, T>;
    using impl = typename base::impl;

public:

    template <memory_order Order = memory_order::seq_cst>
    void store(T v) const noexcept
    {
        impl::template store<Order>(storage_access::get(static_cast<const Derived&>(*this)), v);
    }

    template <memory_order Order = memory_order::seq_cst>
    T exchange(T v) const noexcept
    {
        return impl::template exchange<Order>(storage_access::get(static_cast<const Derived&>(*this)), v);
    }

    template <memory_order Success = memory_order::seq_cst, memory_order Failure = memory_order::seq_cst>
    bool compare_exchange_strong(T& expected, T desired) const noexcept
    {
        return impl::template compare_exchange_strong<Success, Failure>(
            storage_access::get(static_cast<const Derived&>(*this)), expected, desired);
    }

    template <memory_order Success = memory_order::seq_cst, memory_order Failure = memory_order::seq_cst>
    bool compare_exchange_weak(T& expected, T desired) const noexcept
    {
        return impl::template compare_exchange_weak<Success, Failure>(
            storage_access::get(static_cast<const Derived&>(*this)), expected, desired);
    }
};

//=============================================================================
// Integral operations
//=============================================================================

template <typename T>
constexpr T wrap_add(T a, T b) noexcept
{
    // unsigned math: signed overflow wraps instead of UB
    using U = typename traits::make_unsigned<T>::type;
    return static_cast<T>(static_cast<U>(a) + static_cast<U>(b));
}

template <typename T>
constexpr T wrap_sub(T a, T b) noexcept
{
    using U = typename traits::make_unsigned<T>::type;
    return static_cast<T>(static_cast<U>(a) - static_cast<U>(b));
}

template <typename Derived, typename T, bool IsRef>
class integral_mutators;

template <typename Derived, typename T>
class integral_mutators<Derived, T, false> : public mutators<Derived, T, false>
{
    using base = atomic_base<Derived, T>;
    using impl = typename base::impl;

public:

    template <memory_order Order = memory_order::seq_cst>
    T fetch_add(T v) noexcept
    {
        return impl::template fetch_add<Order>(storage_access::get(static_cast<Derived&>(*this)), v);
    }
    template <memory_order Order = memory_order::seq_cst>
    T fetch_sub(T v) noexcept
    {
        return impl::template fetch_sub<Order>(storage_access::get(static_cast<Derived&>(*this)), v);
    }
    template <memory_order Order = memory_order::seq_cst>
    T fetch_and(T v) noexcept
    {
        return impl::template fetch_and<Order>(storage_access::get(static_cast<Derived&>(*this)), v);
    }
    template <memory_order Order = memory_order::seq_cst>
    T fetch_or(T v) noexcept
    {
        return impl::template fetch_or<Order>(storage_access::get(static_cast<Derived&>(*this)), v);
    }
    template <memory_order Order = memory_order::seq_cst>
    T fetch_xor(T v) noexcept
    {
        return impl::template fetch_xor<Order>(storage_access::get(static_cast<Derived&>(*this)), v);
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

template <typename Derived, typename T>
class integral_mutators<Derived, T, true> : public mutators<Derived, T, true>
{
    using base = atomic_base<Derived, T>;
    using impl = typename base::impl;

public:

    template <memory_order Order = memory_order::seq_cst>
    T fetch_add(T v) const noexcept
    {
        return impl::template fetch_add<Order>(storage_access::get(static_cast<const Derived&>(*this)), v);
    }
    template <memory_order Order = memory_order::seq_cst>
    T fetch_sub(T v) const noexcept
    {
        return impl::template fetch_sub<Order>(storage_access::get(static_cast<const Derived&>(*this)), v);
    }
    template <memory_order Order = memory_order::seq_cst>
    T fetch_and(T v) const noexcept
    {
        return impl::template fetch_and<Order>(storage_access::get(static_cast<const Derived&>(*this)), v);
    }
    template <memory_order Order = memory_order::seq_cst>
    T fetch_or(T v) const noexcept
    {
        return impl::template fetch_or<Order>(storage_access::get(static_cast<const Derived&>(*this)), v);
    }
    template <memory_order Order = memory_order::seq_cst>
    T fetch_xor(T v) const noexcept
    {
        return impl::template fetch_xor<Order>(storage_access::get(static_cast<const Derived&>(*this)), v);
    }

    T operator++() const noexcept
    {
        return wrap_add(fetch_add(T(1)), T(1));
    }
    T operator++(int) const noexcept
    {
        return fetch_add(T(1));
    }
    T operator--() const noexcept
    {
        return wrap_sub(fetch_sub(T(1)), T(1));
    }
    T operator--(int) const noexcept
    {
        return fetch_sub(T(1));
    }
    T operator+=(T v) const noexcept
    {
        return wrap_add(fetch_add(v), v);
    }
    T operator-=(T v) const noexcept
    {
        return wrap_sub(fetch_sub(v), v);
    }
    T operator&=(T v) const noexcept
    {
        return static_cast<T>(fetch_and(v) & v);
    }
    T operator|=(T v) const noexcept
    {
        return static_cast<T>(fetch_or(v) | v);
    }
    T operator^=(T v) const noexcept
    {
        return static_cast<T>(fetch_xor(v) ^ v);
    }
};

//=============================================================================
// Integers (except bool) get the arithmetic interface.
//=============================================================================

template <typename Derived, typename T, bool IsRef, bool = cpu::atomic::_priv::is_arith_int<T>::value>
struct base_select
{
    using type = mutators<Derived, T, IsRef>;
};

template <typename Derived, typename T, bool IsRef>
struct base_select<Derived, T, IsRef, true>
{
    using type = integral_mutators<Derived, T, IsRef>;
};

} // namespace _priv

//=============================================================================
// atomic<T>
//=============================================================================

template <typename T>
class atomic : public _priv::base_select<atomic<T>, T, false>::type
{
    using base = typename _priv::base_select<atomic<T>, T, false>::type;
    using impl = _priv::impl_for<T>;
    using storage_type = typename impl::storage_type;

    friend struct _priv::storage_access;

    // The owner controls its own placement, so it can always use the full
    // native alignment of the storage type.
    alignas(impl::required_alignment) storage_type m_storage{};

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
        : m_storage(impl::to_storage(v))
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
class atomic_ref : public _priv::base_select<atomic_ref<T>, T, true>::type
{
    using impl = _priv::impl_for<T>;
    using storage_type = typename impl::storage_type;

    static_assert(impl::storage_size == sizeof(T),
        "atomic_ref<T> requires sizeof(T) to match a native atomic size; use atomic<T> for padded types");

    friend struct _priv::storage_access;

    T* m_ptr;

    // The reference is const, the referenced object is not.
    // as_storage() also asserts the alignment on every access.
    volatile storage_type& get_storage() const noexcept
    {
        return cpu::atomic::_priv::as_storage(static_cast<volatile T*>(m_ptr));
    }

public:

    // The referenced object must be at least this aligned (e.g. 8 for uint64_t
    // on 32-bit x86, where alignof(uint64_t) is only 4).
    static constexpr size_t required_alignment = impl::required_alignment;

    explicit atomic_ref(T& obj) noexcept
        : m_ptr(&obj)
    {
        VX_ASSERT((reinterpret_cast<uintptr_t>(&obj) & (required_alignment - 1)) == 0);
    }

    atomic_ref(const atomic_ref&) noexcept = default;
    atomic_ref& operator=(const atomic_ref&) = delete;

    T operator=(T v) const noexcept
    {
        this->store(v);
        return v;
    }
};

#if VX_CPP_STANDARD >= 17

template <typename T>
atomic_ref(T&) -> atomic_ref<T>;

#endif

template <typename T>
VX_FORCE_INLINE atomic_ref<T> make_atomic_ref(T& value) noexcept
{
    return atomic_ref<T>(value);
}

} // namespace atomic
} // namespace vx
