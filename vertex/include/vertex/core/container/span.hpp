#pragma once

#include "vertex/core/container/_common/pointer_iterator.hpp"
#include "vertex/core/container/array.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/initializer_list.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/enable_if.hpp"
#include "vertex/core/traits/is_convertible.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_reference.hpp"

namespace vx {

constexpr size_t dynamic_extent = static_cast<size_t>(-1);

namespace detail {

template <typename T, size_t Extent>
struct extent_data
{
    using pointer = T*;
    constexpr extent_data() noexcept = default;

    constexpr explicit extent_data(pointer ptr, const size_t) noexcept
        : data(ptr)
    {}

    pointer data = nullptr;
    static constexpr size_t size = Extent;
};

template <typename T>
struct extent_data<T, dynamic_extent>
{
    using pointer = T*;
    constexpr extent_data() noexcept = default;

    constexpr explicit extent_data(pointer ptr, const size_t count) noexcept
        : data(ptr), size(count)
    {}

    pointer data = nullptr;
    size_t size = 0;
};

} // namespace detail

template <typename T, size_t Extent = dynamic_extent>
class span
{
public:

    //=========================================================================
    // member types
    //=========================================================================

    using value_type = typename traits::remove_cv<T>::type;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    using iterator = detail::pointer_iterator<span, T>;
    using const_iterator = detail::pointer_iterator<span, const value_type>;
    using reverse_iterator = detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = detail::reverse_pointer_iterator<const_iterator>;

    static constexpr auto extent = Extent;

private:

    using data_type = detail::extent_data<T, Extent>;
    data_type m_data;

    template <typename IT, typename = void>
    struct is_compatible_iterator : traits::false_type
    {};


    template <typename IT>
    struct is_compatible_iterator<
        IT,
        typename traits::enable_if<traits::is_iterator<IT>::value>::type> : traits::bool_constant<traits::is_convertible<typename traits::remove_reference<typename traits::iter_reference<IT>::type>::type (*)[], T (*)[]>::value>
    {};

    template <typename IT, typename S>
    struct is_compatible_sentinel
    {
    private:

        static constexpr bool iter_ok = is_compatible_iterator<IT>::value;

        template <typename X = IT, typename Y = S>
        static auto test(int) -> decltype(

            // 1. Comparable (sentinel_for requirement)
            static_cast<bool>(traits::declval<X>() == traits::declval<Y>()),

            // 2. If sized sentinel: both subtractions must be valid
            static_cast<typename std::iterator_traits<X>::difference_type>(
                traits::declval<Y>() - traits::declval<X>()),
            static_cast<typename std::iterator_traits<X>::difference_type>(
                traits::declval<X>() - traits::declval<Y>()),

            traits::true_type{});

        template <typename, typename>
        static traits::false_type test(...);

    public:

        static constexpr bool value = iter_ok && decltype(test<IT, S>(0))::value;
    };

public:

    //=========================================================================
    // constructors
    //=========================================================================

    VX_FN_REQUIRES(extent == 0 || extent == dynamic_extent)
    constexpr span() noexcept
    {
    }

    constexpr span(const span&) noexcept = default;
    constexpr span& operator=(const span&) noexcept = default;

    template <typename U, VX_REQUIRES(traits::is_same<U, T>::value)>
    constexpr span(U* ptr, size_type count) noexcept
        : m_data(ptr, count)
    {}

    template <typename IT, VX_REQUIRES(extent != dynamic_extent && is_compatible_iterator<IT>::value)>
    constexpr explicit span(IT first, size_type count) noexcept
        : m_data(mem::to_address(first), count)
    {}

    template <typename IT, VX_REQUIRES(extent == dynamic_extent && is_compatible_iterator<IT>::value)>
    constexpr span(IT first, size_type count) noexcept
        : m_data(mem::to_address(first), count)
    {}

    template <typename IT, typename S, VX_REQUIRES(extent == dynamic_extent && is_compatible_sentinel<IT, S>::value)>
    constexpr span(IT first, S last) noexcept
        : m_data(mem::to_address(first), static_cast<size_type>(last - first))
    {}

    template <typename IT, typename S, VX_REQUIRES(extent != dynamic_extent && is_compatible_sentinel<IT, S>::value)>
    constexpr explicit span(IT first, S last) noexcept
        : m_data(mem::to_address(first), static_cast<size_type>(last - first))
    {}

    template <size_t N = extent, VX_REQUIRES((extent == dynamic_extent || extent == N))>
    constexpr span(T (&arr)[N]) noexcept
        : m_data(arr, N)
    {}

    template <typename U, size_t N, VX_REQUIRES((extent == dynamic_extent || extent == N) && traits::is_convertible<U (*)[], T (*)[]>::value)>
    constexpr span(array<U, N>& arr) noexcept
        : m_data(arr.data(), N)
    {}

    template <typename U, size_t N, VX_REQUIRES((extent == dynamic_extent || extent == N) && traits::is_convertible<const U (*)[], T (*)[]>::value)>
    constexpr span(const array<U, N>& arr) noexcept
        : m_data(arr.data(), N)
    {}

    VX_FN_REQUIRES(extent != dynamic_extent)
    constexpr span(std::initializer_list<T> init) noexcept
        : m_data(init.begin(), init.size())
    {}

    template <typename U, size_t E, VX_REQUIRES((extent == dynamic_extent || E == dynamic_extent || extent == E) && traits::is_convertible<U (*)[], T (*)[]>::value)>
    constexpr span(const span<U, E>& other) noexcept
        : m_data(other.data(), other.size())
    {
        VX_ASSERT(extent == dynamic_extent || other.size() == extent);
    }

    //=========================================================================
    // element access
    //=========================================================================

    constexpr reference front() const noexcept
    {
        VX_ASSERT(size() > 0);
        return m_data.data[0];
    }

    constexpr reference back() const noexcept
    {
        const size_type count = size();
        VX_ASSERT(count > 0);
        return m_data.data[count - 1];
    }

    constexpr pointer data() const noexcept
    {
        return m_data.data;
    }

    constexpr reference operator[](const size_type i) const noexcept
    {
        VX_ASSERT(i < size());
        return m_data.data[i];
    }

    constexpr expected<reference, error> at(const size_type i) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= size(), err::out_of_range);
        return operator[](i);
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() const noexcept
    {
        return iterator(m_data.data);
    }

    iterator end() const noexcept
    {
        return iterator(m_data.data + m_data.size);
    }

    const_iterator cbegin() const noexcept
    {
        return const_iterator(m_data.data);
    }

    const_iterator cend() const noexcept
    {
        return const_iterator(m_data.data + m_data.size);
    }

    reverse_iterator rbegin() const noexcept
    {
        return reverse_iterator(end());
    }

    reverse_iterator rend() const noexcept
    {
        return reverse_iterator(begin());
    }

    const_reverse_iterator crbegin() const noexcept
    {
        return const_reverse_iterator(cend());
    }

    const_reverse_iterator crend() const noexcept
    {
        return const_reverse_iterator(cbegin());
    }

    //=========================================================================
    // size
    //=========================================================================

    constexpr size_type size() const noexcept
    {
        return m_data.size;
    }

    constexpr bool empty() const noexcept
    {
        return size() == 0;
    }

    size_type size_bytes() const noexcept
    {
        return size() * sizeof(value_type);
    }

    //=========================================================================
    // sub-range
    //=========================================================================

    template <size_type N>
    constexpr span<T, N> first() const noexcept
    {
        VX_ASSERT(N <= size());
        return span<T, N>(m_data.data, N);
    }

    constexpr span<T> first(const size_type count) const noexcept
    {
        VX_ASSERT(count <= size());
        return span<T>(m_data.data, count);
    }

    template <size_type N>
    constexpr span<T, N> last() const noexcept
    {
        VX_ASSERT(N <= size());
        return span<T, N>(m_data.data + (size() - N), N);
    }

    constexpr span<T> last(const size_type count) const noexcept
    {
        VX_ASSERT(count <= size());
        return span<T>(m_data.data + (size() - count), count);
    }

    template <size_type Off, size_type N = dynamic_extent>
    constexpr auto subspan() const noexcept
    {
        static_assert(Off <= Extent || Extent == dynamic_extent, "Off out of range");
        VX_ASSERT(Off <= size());

        using return_span_t = span<T, (N != dynamic_extent ? N : (Extent != dynamic_extent ? Extent - Off : dynamic_extent))>;
        size_type new_size = (N != dynamic_extent ? N : size() - Off);
        VX_ASSERT(Off + new_size <= size());

        return return_span_t(m_data.data + Off, new_size);
    }

    constexpr span<T> subspan(size_type off, size_type count = dynamic_extent) const noexcept
    {
        VX_ASSERT(off <= size());

        const size_type r = (count == dynamic_extent ? (size() - off) : count);
        VX_ASSERT(off + r <= size());

        return span<T>(m_data.data + off, r);
    }
};

} // namespace vx
