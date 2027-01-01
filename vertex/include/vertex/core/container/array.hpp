#pragma once

#include "vertex/core/algorithm/compare.hpp"
#include "vertex/core/algorithm/fill.hpp"
#include "vertex/core/container/_common/pointer_iterator.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/functional/hash.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"
#include "vertex/core/traits/requires.hpp"
#include "vertex/core/utility.hpp"

namespace vx {

template <typename T, size_t N>
class array
{
public:

    //=========================================================================
    // member types
    //=========================================================================

    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    using iterator = detail::pointer_iterator<array, T>;
    using const_iterator = detail::pointer_iterator<array, const T>;
    using reverse_iterator = detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = detail::reverse_pointer_iterator<const_iterator>;

    //=========================================================================
    // element access
    //=========================================================================

    constexpr T* data() noexcept
    {
        return _m_array;
    }

    constexpr const T* data() const noexcept
    {
        return _m_array;
    }

    constexpr T& front() noexcept
    {
        return _m_array[0];
    }

    constexpr const T& front() const noexcept
    {
        return _m_array[0];
    }

    constexpr T& back() noexcept
    {
        return _m_array[N - 1];
    }

    constexpr const T& back() const noexcept
    {
        return _m_array[N - 1];
    }

    constexpr T& operator[](size_type i) noexcept
    {
        VX_ASSERT(i < N);
        return _m_array[i];
    }

    constexpr const T& operator[](size_type i) const noexcept
    {
        VX_ASSERT(i < N);
        return _m_array[i];
    }

    constexpr expected<T&, error> at(size_type i) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= N, err::out_of_range);
        return _m_array[i];
    }

    constexpr expected<const T&, error> at(size_type i) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= N, err::out_of_range);
        return _m_array[i];
    }

    //=========================================================================
    // iterators
    //=========================================================================

    constexpr iterator begin() noexcept
    {
        return iterator(_m_array);
    }

    constexpr const_iterator begin() const noexcept
    {
        return const_iterator(_m_array);
    }

    constexpr const_iterator cbegin() const noexcept
    {
        return begin();
    }

    constexpr iterator end() noexcept
    {
        return iterator(_m_array + N);
    }

    constexpr const_iterator end() const noexcept
    {
        return const_iterator(_m_array + N);
    }

    constexpr const_iterator cend() const noexcept
    {
        return end();
    }

    constexpr reverse_iterator rbegin() noexcept
    {
        return reverse_iterator(end());
    }

    constexpr const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    constexpr const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    constexpr reverse_iterator rend() noexcept
    {
        return reverse_iterator(begin());
    }

    constexpr const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }

    constexpr const_reverse_iterator crend() const noexcept
    {
        return rend();
    }

    //=========================================================================
    // operations
    //=========================================================================

    constexpr void fill(const T& value)
    {
        range::fill(_m_array, N, value);
    }

    constexpr void swap(array& other) noexcept
    {
        // std::swap is not constexpr before C++20
        if (traits::is_constant_evaluated())
        {
            for (size_type i = 0; i < N; ++i)
            {
                T tmp = vx::move(_m_array[i]);
                _m_array[i] = vx::move(other._m_array[i]);
                other._m_array[i] = vx::move(tmp);
            }
        }
        else
        {
            vx::swap(_m_array, other._m_array);
        }
    }

    //=========================================================================
    // size
    //=========================================================================

    static constexpr bool empty() noexcept
    {
        return false;
    }

    static constexpr size_type size() noexcept
    {
        return N;
    }

    static constexpr size_type size_bytes() noexcept
    {
        return size() * sizeof(T);
    }

    static constexpr size_type max_size() noexcept
    {
        return mem::max_array_size<T>();
    }

    //=========================================================================
    // comparison
    //=========================================================================

    constexpr friend bool operator==(const array& lhs, const array& rhs)
    {
        return range::compare(lhs._m_array, rhs._m_array, size()) == 0;
    }

    constexpr friend bool operator!=(const array& lhs, const array& rhs)
    {
        return !operator==(lhs, rhs);
    }

    constexpr friend bool operator<(const array& lhs, const array& rhs)
    {
        return range::compare(lhs._m_array, rhs._m_array, size()) < 0;
    }

    constexpr friend bool operator>(const array& lhs, const array& rhs)
    {
        return rhs < lhs;
    }

    constexpr friend bool operator<=(const array& lhs, const array& rhs)
    {
        return !(rhs < lhs);
    }

    constexpr friend bool operator>=(const array& lhs, const array& rhs)
    {
        return !(lhs < rhs);
    }

    // this must be public to support aggregate initialization
    // https://en.cppreference.com/w/cpp/language/aggregate_initialization.html
    T _m_array[N];
};

//=========================================================================

template <typename T>
class array<T, 0>
{
public:

    //=========================================================================
    // member types
    //=========================================================================

    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    using iterator = detail::pointer_iterator<array, T>;
    using const_iterator = detail::pointer_iterator<array, const T>;
    using reverse_iterator = detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = detail::reverse_pointer_iterator<const_iterator>;

    //=========================================================================
    // element access
    //=========================================================================

    constexpr T* data() noexcept
    {
        return nullptr;
    }

    constexpr const T* data() const noexcept
    {
        return nullptr;
    }

    constexpr T& front() noexcept
    {
        VX_ASSERT(false);
        return *data();
    }

    constexpr const T& front() const noexcept
    {
        VX_ASSERT(false);
        return *data();
    }

    constexpr T& back() noexcept
    {
        VX_ASSERT(false);
        return *data();
    }

    constexpr const T& back() const noexcept
    {
        VX_ASSERT(false);
        return *data();
    }

    constexpr T& operator[](size_type) noexcept
    {
        VX_ASSERT(false);
        return *data();
    }

    constexpr const T& operator[](size_type) const noexcept
    {
        VX_ASSERT(false);
        return *data();
    }

    constexpr expected<T&, error> at(size_type) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(true, err::out_of_range);
    }

    constexpr expected<const T&, error> at(size_type) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(true, err::out_of_range);
    }

    //=========================================================================
    // iterators
    //=========================================================================

    constexpr iterator begin() noexcept
    {
        return iterator{};
    }

    constexpr const_iterator begin() const noexcept
    {
        return const_iterator{};
    }

    constexpr const_iterator cbegin() const noexcept
    {
        return begin();
    }

    constexpr iterator end() noexcept
    {
        return iterator{};
    }

    constexpr const_iterator end() const noexcept
    {
        return const_iterator{};
    }

    constexpr const_iterator cend() const noexcept
    {
        return end();
    }

    constexpr reverse_iterator rbegin() noexcept
    {
        return reverse_iterator(end());
    }

    constexpr const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    constexpr const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    constexpr reverse_iterator rend() noexcept
    {
        return reverse_iterator(begin());
    }

    constexpr const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }

    constexpr const_reverse_iterator crend() const noexcept
    {
        return rend();
    }

    //=========================================================================
    // operations
    //=========================================================================

    constexpr void fill(const T&) noexcept
    {}

    constexpr void swap(array&) noexcept
    {}

    //=========================================================================
    // size
    //=========================================================================

    static constexpr bool empty() noexcept
    {
        return true;
    }

    static constexpr size_type size() noexcept
    {
        return 0;
    }

    static constexpr size_type size_bytes() noexcept
    {
        return 0;
    }

    static constexpr size_type max_size() noexcept
    {
        return mem::max_array_size<T>();
    }

    //=========================================================================
    // comparison
    //=========================================================================

    constexpr friend bool operator==(const array&, const array&)
    {
        return true;
    }

    constexpr friend bool operator!=(const array&, const array&)
    {
        return false;
    }

    constexpr friend bool operator<(const array&, const array&)
    {
        return false;
    }

    constexpr friend bool operator>(const array&, const array&)
    {
        return false;
    }

    constexpr friend bool operator<=(const array&, const array&)
    {
        return true;
    }

    constexpr friend bool operator>=(const array&, const array&)
    {
        return true;
    }
};

//=========================================================================
// hashing
//=========================================================================

template <typename T, size_t N>
struct hash<array<T, N>, VX_TRAITS_REQUIRES_TYPE(hashing::is_hashable<T>::value)>
{
    using is_avalanching = void;

    hash_t operator()(const array<T, N>& a) const noexcept
    {
        hash_t h = 0;
        for (const T& v : a)
        {
            h = hashing::combine(h, static_cast<hash_t>(hash<T>()(v)));
        }
        return h;
    }
};

} // namespace vx
