#pragma once

#include "vertex/base/error/verify.hpp"
#include "vertex/base/memory/addressof.hpp"
#include "vertex/base/memory/object_lifetime.hpp"
#include "vertex/base/memory/variant_storage.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/conditional.hpp"
#include "vertex/base/traits/decay.hpp"
#include "vertex/base/traits/is_constructible.hpp"
#include "vertex/base/traits/is_convertible.hpp"
#include "vertex/base/traits/is_copy_constructible.hpp"
#include "vertex/base/traits/is_reference.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/is_trivially_copy_assignable.hpp"
#include "vertex/base/traits/is_trivially_copyable.hpp"
#include "vertex/base/traits/is_trivially_destructible.hpp"
#include "vertex/base/traits/is_trivially_move_assignable.hpp"
#include "vertex/base/traits/is_trivially_move_constructible.hpp"
#include "vertex/base/utility.hpp"

namespace vx {

//=============================================================================
// unexpected
//=============================================================================

template <typename E>
struct unexpected
{
    E error;
};

template <typename E>
auto make_unexpected(E&& e)
{
    return unexpected<typename traits::decay<E>::type>{ vx::forward<E>(e) };
}

namespace detail {

template <typename U>
struct is_unexpected : traits::false_type
{};

template <typename E2>
struct is_unexpected<unexpected<E2>> : traits::true_type
{};

// Maps a type to what actually gets placed in the sink.
// Ordinary T -> T. Reference T& -> T*, since aligned_storage (like any
// object-based sink) can only construct/hold actual objects.
template <typename T>
struct storage_traits
{
    using stored_type = T;

    template <typename Storage, typename... Args>
    static void construct(Storage& s, Args&&... args)
    {
        s.template construct<stored_type>(vx::forward<Args>(args)...);
    }

    template <typename Storage>
    static void destroy(Storage& s) noexcept
    {
        s.template destroy<stored_type>();
    }

    template <typename Storage>
    static T& get(Storage& s) noexcept
    {
        return s.template get<stored_type>();
    }

    template <typename Storage>
    static const T& get(const Storage& s) noexcept
    {
        return s.template get<stored_type>();
    }

    template <typename Storage>
    static T&& get_rv(Storage& s) noexcept
    {
        return vx::move(s.template get<stored_type>());
    }
};

template <typename T>
struct storage_traits<T&>
{
    using stored_type = T*;

    template <typename Storage>
    static void construct(Storage& s, T& ref) noexcept
    {
        s.template construct<stored_type>(mem::addressof(ref));
    }

    template <typename Storage>
    static void destroy(Storage&) noexcept
    {
        // trivial: nothing owned, nothing to run
    }

    template <typename Storage>
    static T& get(Storage& s) noexcept
    {
        return *s.template get<stored_type>();
    }

    template <typename Storage>
    static T& get(const Storage& s) noexcept
    {
        return *s.template get<stored_type>();
    }

    template <typename Storage>
    static T& get_rv(Storage& s) noexcept
    {
        return get(s);
    }
};

// Storage for two trivial alternatives. variant_storage can't be copied, because it does
// not know what it holds. Here copying the bytes is right for both alternatives, so the
// compiler generated copy is used, which keeps expected trivially copyable.
template <typename V, typename E>
union trivial_expected_storage
{
    V m_value;
    E m_error;

    // neither alternative is active
    trivial_expected_storage() noexcept
    {}

    template <typename T, typename... Args>
    void construct(Args&&... args)
    {
        mem::construct_in_place<T>(mem::addressof(get<T>()), vx::forward<Args>(args)...);
    }

    template <typename T>
    void destroy() noexcept
    {}

    template <typename T>
    T& get() noexcept
    {
        return *reinterpret_cast<T*>(this);
    }

    template <typename T>
    const T& get() const noexcept
    {
        return *reinterpret_cast<const T*>(this);
    }
};

// Everything a T can do is trivial. A T that can't be copied is fine as long as it can be
// moved: the copy of expected is then deleted too.
// clang-format off
template <typename T>
struct is_trivial_alternative : traits::bool_constant<
    traits::is_trivially_copyable<T>::value &&
    traits::is_trivially_move_constructible<T>::value &&
    traits::is_trivially_move_assignable<T>::value &&
    (traits::is_trivially_copy_assignable<T>::value || !traits::is_copy_constructible<T>::value)>
{};
// clang-format on

template <typename T, typename E>
struct expected_storage
{
    using value_traits = storage_traits<T>;
    using error_traits = storage_traits<E>;

    using value_stored = typename value_traits::stored_type;
    using error_stored = typename error_traits::stored_type;

    static constexpr bool is_trivially_copyable =
        is_trivial_alternative<value_stored>::value &&
        is_trivial_alternative<error_stored>::value;

    static constexpr bool is_copyable =
        traits::is_copy_constructible<value_stored>::value &&
        traits::is_copy_constructible<error_stored>::value;

    using type = typename traits::conditional<
        is_trivially_copyable,
        trivial_expected_storage<value_stored, error_stored>,
        mem::variant_storage<value_stored, error_stored>>::type;
};

//=============================================================================
// expected_storage_base
//=============================================================================

// The storage and the flag are one member and not two members of the base. The padding
// after a base class does not belong to it, so copying it has to be done in pieces, which
// is several times slower for small types. A member is copied whole.
template <typename Storage>
struct expected_data
{
    Storage storage;
    bool has_value;
};

template <typename T, typename E>
struct expected_storage_traits
{
    using value_traits = storage_traits<T>;
    using error_traits = storage_traits<E>;
    using storage_type = typename expected_storage<T, E>::type;

    static constexpr bool is_trivial =
        traits::is_trivially_destructible<typename value_traits::stored_type>::value &&
        traits::is_trivially_destructible<typename error_traits::stored_type>::value;
};

template <typename T, typename E, bool = expected_storage_traits<T, E>::is_trivial>
struct expected_storage_base
{
    using value_traits = typename expected_storage_traits<T, E>::value_traits;
    using error_traits = typename expected_storage_traits<T, E>::error_traits;
    using storage_type = typename expected_storage_traits<T, E>::storage_type;

    expected_data<storage_type> m_data;

    explicit expected_storage_base(bool has_value) noexcept
    {
        m_data.has_value = has_value;
    }

    // non-trivial: must actually tear down whichever alternative is active
    ~expected_storage_base()
    {
        destroy();
    }

    void destroy() noexcept
    {
        if (m_data.has_value)
        {
            value_traits::destroy(m_data.storage);
        }
        else
        {
            error_traits::destroy(m_data.storage);
        }
    }
};

template <typename T, typename E>
struct expected_storage_base<T, E, true>
{
    using value_traits = typename expected_storage_traits<T, E>::value_traits;
    using error_traits = typename expected_storage_traits<T, E>::error_traits;
    using storage_type = typename expected_storage_traits<T, E>::storage_type;

    expected_data<storage_type> m_data;

    explicit expected_storage_base(bool has_value) noexcept
    {
        m_data.has_value = has_value;
    }

    // trivial: both alternatives are trivially destructible. The destructor is not
    // declared, not even as defaulted, because that would remove the implicit move.

    void destroy() noexcept
    {
        if (m_data.has_value)
        {
            value_traits::destroy(m_data.storage);
        }
        else
        {
            error_traits::destroy(m_data.storage);
        }
    }
};

//=============================================================================
// expected_copy_base: copy and move
//=============================================================================

template <typename T, typename E, bool = expected_storage<T, E>::is_trivially_copyable>
struct expected_copy_base : expected_storage_base<T, E>
{
    using base = expected_storage_base<T, E>;
    using value_traits = typename base::value_traits;
    using error_traits = typename base::error_traits;

    explicit expected_copy_base(bool has_value) noexcept
        : base(has_value)
    {}

    expected_copy_base(const expected_copy_base& other) noexcept
        : base(other.m_data.has_value)
    {
        construct_from(other);
    }

    expected_copy_base(expected_copy_base&& other) noexcept
        : base(other.m_data.has_value)
    {
        construct_from(vx::move(other));
    }

    ~expected_copy_base() = default;

    expected_copy_base& operator=(const expected_copy_base& other) noexcept
    {
        if (this != &other)
        {
            base::destroy();
            base::m_data.has_value = other.m_data.has_value;
            construct_from(other);
        }

        return *this;
    }

    expected_copy_base& operator=(expected_copy_base&& other) noexcept
    {
        if (this != &other)
        {
            base::destroy();
            base::m_data.has_value = other.m_data.has_value;
            construct_from(vx::move(other));
        }

        return *this;
    }

private:

    void construct_from(const expected_copy_base& other) noexcept
    {
        if (base::m_data.has_value)
        {
            value_traits::construct(base::m_data.storage, value_traits::get(other.m_data.storage));
        }
        else
        {
            error_traits::construct(base::m_data.storage, error_traits::get(other.m_data.storage));
        }
    }

    void construct_from(expected_copy_base&& other) noexcept
    {
        if (base::m_data.has_value)
        {
            value_traits::construct(base::m_data.storage, value_traits::get_rv(other.m_data.storage));
        }
        else
        {
            error_traits::construct(base::m_data.storage, error_traits::get_rv(other.m_data.storage));
        }
    }
};

// trivial: nothing is declared, so the compiler generated ones stay trivial
template <typename T, typename E>
struct expected_copy_base<T, E, true> : expected_storage_base<T, E>
{
    using expected_storage_base<T, E>::expected_storage_base;
};

//=============================================================================
// expected_base: removes the copy if an alternative has none
//
// One chain of bases and not a second, empty base: MSVC gives that one space.
//=============================================================================

template <typename T, typename E, bool = expected_storage<T, E>::is_copyable>
struct expected_base : expected_copy_base<T, E>
{
    using expected_copy_base<T, E>::expected_copy_base;
};

template <typename T, typename E>
struct expected_base<T, E, false> : expected_copy_base<T, E>
{
    using expected_copy_base<T, E>::expected_copy_base;

    expected_base(const expected_base&) = delete;
    expected_base(expected_base&&) noexcept = default;
    ~expected_base() = default;

    expected_base& operator=(const expected_base&) = delete;
    expected_base& operator=(expected_base&&) noexcept = default;
};

} // namespace detail

//=============================================================================
// expected
//=============================================================================

template <typename T, typename E>
class expected : private detail::expected_base<T, E>
{
    using base = detail::expected_base<T, E>;
    using value_traits = typename base::value_traits;
    using error_traits = typename base::error_traits;
    using storage_type = typename base::storage_type;

public:

    //=====================================
    // constructors
    //=====================================

    template <
        typename U = T,
        VX_REQUIRES(!traits::is_same<expected, typename traits::decay<U>::type>::value &&
            !detail::is_unexpected<typename traits::decay<U>::type>::value &&
            traits::is_constructible<T, U&&>::value)>
    expected(U&& value) noexcept
        : base(true)
    {
        value_traits::construct(base::m_data.storage, vx::forward<U>(value));
    }

    expected(const unexpected<E>& unex) noexcept
        : base(false)
    {
        error_traits::construct(base::m_data.storage, unex.error);
    }

    expected(unexpected<E>&& unex) noexcept
        : base(false)
    {
        // forward and not move: a reference stays one
        error_traits::construct(base::m_data.storage, vx::forward<E>(unex.error));
    }

    // from another error type that converts to E
    template <typename E2, VX_REQUIRES(!traits::is_same<E, E2>::value && !traits::is_reference<E>::value && traits::is_convertible<const E2&, E>::value)>
    expected(const unexpected<E2>& unex) noexcept
        : base(false)
    {
        error_traits::construct(base::m_data.storage, static_cast<E>(unex.error));
    }

    //=====================================
    // copy / move / destructor
    //=====================================

    // All defaulted, so each one is trivial, non-trivial or deleted as the bases say:
    // trivial if it is for both T and E, and deleted if T or E can't be copied.
    expected(const expected&) = default;
    expected(expected&&) = default;
    ~expected() = default;

    expected& operator=(const expected&) = default;
    expected& operator=(expected&&) = default;

    //=====================================
    // observers / accessors
    //=====================================

    bool has_value() const noexcept
    {
        return base::m_data.has_value;
    }

    explicit operator bool() const noexcept
    {
        return base::m_data.has_value;
    }

    T& value() & noexcept
    {
        VX_VERIFY(base::m_data.has_value);
        return value_traits::get(base::m_data.storage);
    }

    const T& value() const& noexcept
    {
        VX_VERIFY(base::m_data.has_value);
        return value_traits::get(base::m_data.storage);
    }

    T&& value() && noexcept
    {
        VX_VERIFY(base::m_data.has_value);
        return value_traits::get_rv(base::m_data.storage);
    }

    E& error() & noexcept
    {
        VX_VERIFY(!base::m_data.has_value);
        return error_traits::get(base::m_data.storage);
    }

    const E& error() const& noexcept
    {
        VX_VERIFY(!base::m_data.has_value);
        return error_traits::get(base::m_data.storage);
    }

    template <typename U>
    T value_or(U&& default_value) const&
    {
        return base::m_data.has_value ? value_traits::get(base::m_data.storage) : static_cast<T>(vx::forward<U>(default_value));
    }

    template <typename U>
    E error_or(U&& default_error) const&
    {
        return !base::m_data.has_value ? error_traits::get(base::m_data.storage) : static_cast<E>(vx::forward<U>(default_error));
    }
};

} // namespace vx
