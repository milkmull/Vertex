#pragma once

#include "vertex/core/error/assert.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/core/types.hpp"
#include "vertex/cpu/atomic/operations.hpp"
#include "vertex/std/atomic/memory_order.hpp"

namespace vx {
namespace atomic {
namespace detail {

//=============================================================================
// Shorthand for the middle layer (order checks and T <-> storage live there)
//=============================================================================

template <typename T>
using impl_for = cpu::atomic::detail::typed<T>;

//=============================================================================
// Lets the bases reach the private get_storage() of the final class.
// The final class must declare:  friend struct detail::storage_access;
// and provide get_storage():
//   atomic     : volatile storage_type& get_storage() noexcept;
//                const volatile storage_type& get_storage() const noexcept;
//   atomic_ref : volatile storage_type& get_storage() const noexcept;
//=============================================================================

struct storage_access
{
    template <typename D>
    static VX_FORCE_INLINE auto get(D& d) noexcept -> decltype(d.get_storage())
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

    VX_FORCE_INLINE T load(memory_order order = memory_order::seq_cst) const noexcept
    {
        return impl::load(storage_access::get(static_cast<const Derived&>(*this)), order);
    }

    VX_FORCE_INLINE operator T() const noexcept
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

    VX_FORCE_INLINE void store(T v, memory_order order = memory_order::seq_cst) noexcept
    {
        impl::store(storage_access::get(static_cast<Derived&>(*this)), v, order);
    }

    VX_FORCE_INLINE T exchange(T v, memory_order order = memory_order::seq_cst) noexcept
    {
        return impl::exchange(storage_access::get(static_cast<Derived&>(*this)), v, order);
    }

    VX_FORCE_INLINE bool compare_exchange_strong(T& expected, T desired, memory_order success_order = memory_order::seq_cst, memory_order failure_order = memory_order::seq_cst) noexcept
    {
        return impl::compare_exchange_strong(
            storage_access::get(static_cast<Derived&>(*this)), expected, desired, success_order, failure_order);
    }

    VX_FORCE_INLINE bool compare_exchange_weak(T& expected, T desired, memory_order success_order = memory_order::seq_cst, memory_order failure_order = memory_order::seq_cst) noexcept
    {
        return impl::compare_exchange_weak(
            storage_access::get(static_cast<Derived&>(*this)), expected, desired, success_order, failure_order);
    }
};

template <typename Derived, typename T>
class mutators<Derived, T, true> : public atomic_base<Derived, T>
{
    using base = atomic_base<Derived, T>;
    using impl = typename base::impl;

public:

    VX_FORCE_INLINE void store(T v, memory_order order = memory_order::seq_cst) const noexcept
    {
        impl::store(storage_access::get(static_cast<const Derived&>(*this)), v, order);
    }

    VX_FORCE_INLINE T exchange(T v, memory_order order = memory_order::seq_cst) const noexcept
    {
        return impl::exchange(storage_access::get(static_cast<const Derived&>(*this)), v, order);
    }

    VX_FORCE_INLINE bool compare_exchange_strong(T& expected, T desired, memory_order success_order = memory_order::seq_cst, memory_order failure_order = memory_order::seq_cst) const noexcept
    {
        return impl::compare_exchange_strong(
            storage_access::get(static_cast<const Derived&>(*this)), expected, desired, success_order, failure_order);
    }

    VX_FORCE_INLINE bool compare_exchange_weak(T& expected, T desired, memory_order success_order = memory_order::seq_cst, memory_order failure_order = memory_order::seq_cst) const noexcept
    {
        return impl::compare_exchange_weak(
            storage_access::get(static_cast<const Derived&>(*this)), expected, desired, success_order, failure_order);
    }
};

//=============================================================================
// Integral operations
//=============================================================================

template <typename T>
VX_FORCE_INLINE constexpr T wrap_add(T a, T b) noexcept
{
    // unsigned math: signed overflow wraps instead of UB
    using U = typename traits::make_unsigned<T>::type;
    return static_cast<T>(static_cast<U>(a) + static_cast<U>(b));
}

template <typename T>
VX_FORCE_INLINE constexpr T wrap_sub(T a, T b) noexcept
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

    VX_FORCE_INLINE T fetch_add(T v, memory_order order = memory_order::seq_cst) noexcept
    {
        return impl::fetch_add(storage_access::get(static_cast<Derived&>(*this)), v, order);
    }
    VX_FORCE_INLINE T fetch_sub(T v, memory_order order = memory_order::seq_cst) noexcept
    {
        return impl::fetch_sub(storage_access::get(static_cast<Derived&>(*this)), v, order);
    }
    VX_FORCE_INLINE T fetch_and(T v, memory_order order = memory_order::seq_cst) noexcept
    {
        return impl::fetch_and(storage_access::get(static_cast<Derived&>(*this)), v, order);
    }
    VX_FORCE_INLINE T fetch_or(T v, memory_order order = memory_order::seq_cst) noexcept
    {
        return impl::fetch_or(storage_access::get(static_cast<Derived&>(*this)), v, order);
    }
    VX_FORCE_INLINE T fetch_xor(T v, memory_order order = memory_order::seq_cst) noexcept
    {
        return impl::fetch_xor(storage_access::get(static_cast<Derived&>(*this)), v, order);
    }

    VX_FORCE_INLINE T operator++() noexcept
    {
        return wrap_add(fetch_add(T(1)), T(1));
    }
    VX_FORCE_INLINE T operator++(int) noexcept
    {
        return fetch_add(T(1));
    }
    VX_FORCE_INLINE T operator--() noexcept
    {
        return wrap_sub(fetch_sub(T(1)), T(1));
    }
    VX_FORCE_INLINE T operator--(int) noexcept
    {
        return fetch_sub(T(1));
    }
    VX_FORCE_INLINE T operator+=(T v) noexcept
    {
        return wrap_add(fetch_add(v), v);
    }
    VX_FORCE_INLINE T operator-=(T v) noexcept
    {
        return wrap_sub(fetch_sub(v), v);
    }
    VX_FORCE_INLINE T operator&=(T v) noexcept
    {
        return static_cast<T>(fetch_and(v) & v);
    }
    VX_FORCE_INLINE T operator|=(T v) noexcept
    {
        return static_cast<T>(fetch_or(v) | v);
    }
    VX_FORCE_INLINE T operator^=(T v) noexcept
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

    VX_FORCE_INLINE T fetch_add(T v, memory_order order = memory_order::seq_cst) const noexcept
    {
        return impl::fetch_add(storage_access::get(static_cast<const Derived&>(*this)), v, order);
    }
    VX_FORCE_INLINE T fetch_sub(T v, memory_order order = memory_order::seq_cst) const noexcept
    {
        return impl::fetch_sub(storage_access::get(static_cast<const Derived&>(*this)), v, order);
    }
    VX_FORCE_INLINE T fetch_and(T v, memory_order order = memory_order::seq_cst) const noexcept
    {
        return impl::fetch_and(storage_access::get(static_cast<const Derived&>(*this)), v, order);
    }
    VX_FORCE_INLINE T fetch_or(T v, memory_order order = memory_order::seq_cst) const noexcept
    {
        return impl::fetch_or(storage_access::get(static_cast<const Derived&>(*this)), v, order);
    }
    VX_FORCE_INLINE T fetch_xor(T v, memory_order order = memory_order::seq_cst) const noexcept
    {
        return impl::fetch_xor(storage_access::get(static_cast<const Derived&>(*this)), v, order);
    }

    VX_FORCE_INLINE T operator++() const noexcept
    {
        return wrap_add(fetch_add(T(1)), T(1));
    }
    VX_FORCE_INLINE T operator++(int) const noexcept
    {
        return fetch_add(T(1));
    }
    VX_FORCE_INLINE T operator--() const noexcept
    {
        return wrap_sub(fetch_sub(T(1)), T(1));
    }
    VX_FORCE_INLINE T operator--(int) const noexcept
    {
        return fetch_sub(T(1));
    }
    VX_FORCE_INLINE T operator+=(T v) const noexcept
    {
        return wrap_add(fetch_add(v), v);
    }
    VX_FORCE_INLINE T operator-=(T v) const noexcept
    {
        return wrap_sub(fetch_sub(v), v);
    }
    VX_FORCE_INLINE T operator&=(T v) const noexcept
    {
        return static_cast<T>(fetch_and(v) & v);
    }
    VX_FORCE_INLINE T operator|=(T v) const noexcept
    {
        return static_cast<T>(fetch_or(v) | v);
    }
    VX_FORCE_INLINE T operator^=(T v) const noexcept
    {
        return static_cast<T>(fetch_xor(v) ^ v);
    }
};

//=============================================================================
// Integers (except bool) get the arithmetic interface.
//=============================================================================

template <typename Derived, typename T, bool IsRef, bool = cpu::atomic::detail::is_arith_int<T>::value>
struct base_select
{
    using type = mutators<Derived, T, IsRef>;
};

template <typename Derived, typename T, bool IsRef>
struct base_select<Derived, T, IsRef, true>
{
    using type = integral_mutators<Derived, T, IsRef>;
};

} // namespace detail

//=============================================================================
// atomic<T>
//=============================================================================

template <typename T>
class atomic : public detail::base_select<atomic<T>, T, false>::type
{
    using base = typename detail::base_select<atomic<T>, T, false>::type;
    using impl = detail::impl_for<T>;
    using storage_type = typename impl::storage_type;

    friend struct detail::storage_access;

    // The owner controls its own placement, so it can always use the full
    // native alignment of the storage type.
    alignas(impl::required_alignment) storage_type m_storage{};

    VX_FORCE_INLINE volatile storage_type& get_storage() noexcept
    {
        return m_storage;
    }

    VX_FORCE_INLINE const volatile storage_type& get_storage() const noexcept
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

    VX_FORCE_INLINE T operator=(T v) noexcept
    {
        this->store(v);
        return v;
    }
};

//=============================================================================
// atomic_ref<T>
//=============================================================================

template <typename T>
class atomic_ref : public detail::base_select<atomic_ref<T>, T, true>::type
{
    using impl = detail::impl_for<T>;
    using storage_type = typename impl::storage_type;

    static_assert(sizeof(storage_type) == sizeof(T),
        "atomic_ref<T> requires sizeof(T) to match a native atomic size; use atomic<T> for padded types");

    friend struct detail::storage_access;

    T* m_ptr;

    // The reference is const, the referenced object is not.
    // as_storage() also asserts the alignment on every access.
    VX_FORCE_INLINE volatile storage_type& get_storage() const noexcept
    {
        return cpu::atomic::detail::as_storage(static_cast<volatile T*>(m_ptr));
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

    VX_FORCE_INLINE T operator=(T v) const noexcept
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
