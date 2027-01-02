#pragma once

#include "vertex/base/memory/launder.hpp"
#include "vertex/base/traits/conditional.hpp"
#include "vertex/base/traits/is_copy_assignable.hpp"
#include "vertex/base/traits/is_copy_constructible.hpp"
#include "vertex/base/traits/is_trivially_copyable.hpp"
#include "vertex/base/traits/is_trivially_destructible.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/core/algorithm/copy.hpp"
#include "vertex/core/algorithm/lifetime.hpp"

// Storage for the fixed capacity containers.

namespace vx {
namespace detail {

// The smallest unsigned type that can hold a size in [0, N].
template <size_t N>
using static_size_t = typename traits::conditional<
    (N <= 0xff),
    uint8_t,
    typename traits::conditional<
        (N <= 0xffff),
        uint16_t,
        typename traits::conditional<(N <= 0xffffffff), uint32_t, size_t>::type>::type>::type;

//=========================================================================
// uninitialized slots, trivially destructible when T is
//=========================================================================

template <typename T, size_t N, bool = traits::is_trivially_destructible<T>::value>
struct static_array_storage
{
    alignas(T) unsigned char m_bytes[N * sizeof(T)];
    static_size_t<N> m_size = 0;

    T* slots() noexcept
    {
        return mem::launder(reinterpret_cast<T*>(m_bytes));
    }

    const T* slots() const noexcept
    {
        return mem::launder(reinterpret_cast<const T*>(m_bytes));
    }
};

template <typename T, size_t N>
struct static_array_storage<T, N, false>
{
    alignas(T) unsigned char m_bytes[N * sizeof(T)];
    static_size_t<N> m_size = 0;

    static_array_storage() noexcept = default;
    static_array_storage(const static_array_storage&) = delete;
    static_array_storage& operator=(const static_array_storage&) = delete;

    ~static_array_storage()
    {
        range::destroy(slots(), m_size);
    }

    T* slots() noexcept
    {
        return mem::launder(reinterpret_cast<T*>(m_bytes));
    }

    const T* slots() const noexcept
    {
        return mem::launder(reinterpret_cast<const T*>(m_bytes));
    }
};

//=========================================================================
// copy and move
//=========================================================================

// Trivial copies move all N slots as bytes, used or not.
template <typename T>
struct static_array_is_trivial
{
    static constexpr bool value =
        traits::is_trivially_copyable<T>::value &&
        traits::is_trivially_destructible<T>::value &&
        traits::is_copy_constructible<T>::value &&
        traits::is_copy_assignable<T>::value;
};

template <typename T, size_t N, bool = static_array_is_trivial<T>::value>
struct static_array_base : static_array_storage<T, N>
{};

// Element by element. A moved-from container keeps its size and holds
// moved-from elements.
template <typename T, size_t N>
struct static_array_base<T, N, false> : static_array_storage<T, N>
{
    static_array_base() noexcept = default;

    static_array_base(const static_array_base& other) noexcept
    {
        range::copy_uninitialized_n(this->slots(), other.slots(), other.m_size);
        this->m_size = other.m_size;
    }

    static_array_base(static_array_base&& other) noexcept
    {
        range::move_uninitialized(this->slots(), other.slots(), other.m_size);
        this->m_size = other.m_size;
    }

    static_array_base& operator=(const static_array_base& other) noexcept
    {
        if (this != &other)
        {
            const size_t size = this->m_size;
            const size_t count = other.m_size;
            T* const dst = this->slots();
            const T* const src = other.slots();

            if (count > size)
            {
                range::copy_n(dst, src, size);
                range::copy_uninitialized_n(dst + size, src + size, count - size);
            }
            else
            {
                range::copy_n(dst, src, count);
                range::destroy(dst + count, size - count);
            }

            this->m_size = other.m_size;
        }

        return *this;
    }

    static_array_base& operator=(static_array_base&& other) noexcept
    {
        if (this != &other)
        {
            const size_t size = this->m_size;
            const size_t count = other.m_size;
            T* const dst = this->slots();
            T* const src = other.slots();

            if (count > size)
            {
                range::move(dst, src, size);
                range::move_uninitialized(dst + size, src + size, count - size);
            }
            else
            {
                range::move(dst, src, count);
                range::destroy(dst + count, size - count);
            }

            this->m_size = other.m_size;
        }

        return *this;
    }
};

} // namespace detail
} // namespace vx
