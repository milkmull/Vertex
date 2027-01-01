#pragma once

#include <iterator>

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/error_result.hpp"
#include "vertex/core/error/verify.hpp"
#include "vertex/core/memory/addressof.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_assignable.hpp"
#include "vertex/core/traits/is_base_of.hpp"
#include "vertex/core/traits/is_convertible.hpp"
#include "vertex/core/traits/is_object.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv_ref.hpp"
#include "vertex/core/utility.hpp"

namespace vx {

//==============================================================================
// reverse iterator
//==============================================================================

template <typename IT>
class reverse_iterator
{
public:

    using iterator_type = IT;
    using iterator_category = typename std::iterator_traits<IT>::iterator_category;
    using value_type = typename std::iterator_traits<IT>::value_type;
    using difference_type = typename std::iterator_traits<IT>::difference_type;
    using pointer = typename std::iterator_traits<IT>::pointer;
    using reference = typename std::iterator_traits<IT>::reference;

    reverse_iterator() = default;

    constexpr explicit reverse_iterator(IT it) noexcept
        : m_it(it)
    {}

    template <typename IT2, VX_REQUIRES(traits::is_convertible<const IT2&, IT>::value)>
    constexpr reverse_iterator(const reverse_iterator<IT2>& other) noexcept
        : m_it(other.base())
    {}

    template <typename IT2, VX_REQUIRES(traits::is_assignable<IT&, const IT2&>::value)>
    constexpr reverse_iterator& operator=(const reverse_iterator<IT2>& other) noexcept
    {
        m_it = other.base();
        return *this;
    }

    constexpr iterator_type base() const noexcept
    {
        return m_it;
    }

    constexpr reference operator*() const
    {
        IT tmp = m_it;
        return *--tmp;
    }

    constexpr pointer operator->() const
    {
        return mem::addressof(operator*());
    }

    constexpr reference operator[](difference_type n) const
    {
        return *(*this + n);
    }

    constexpr reverse_iterator& operator++() noexcept
    {
        --m_it;
        return *this;
    }

    constexpr reverse_iterator operator++(int) noexcept
    {
        auto tmp = *this;
        --m_it;
        return tmp;
    }

    constexpr reverse_iterator& operator--() noexcept
    {
        ++m_it;
        return *this;
    }

    constexpr reverse_iterator operator--(int) noexcept
    {
        auto tmp = *this;
        ++m_it;
        return tmp;
    }

    constexpr reverse_iterator operator+(difference_type n) const noexcept
    {
        return reverse_iterator(m_it - n);
    }

    constexpr reverse_iterator& operator+=(difference_type n) noexcept
    {
        m_it -= n;
        return *this;
    }

    constexpr reverse_iterator operator-(difference_type n) const noexcept
    {
        return reverse_iterator(m_it + n);
    }

    constexpr reverse_iterator& operator-=(difference_type n) noexcept
    {
        m_it += n;
        return *this;
    }

private:

    IT m_it{};
};

//==============================================================================

template <typename IT>
constexpr reverse_iterator<IT> operator+(
    typename reverse_iterator<IT>::difference_type n,
    const reverse_iterator<IT>& it) noexcept
{
    return it + n;
}

// note: operands are swapped, since the ordering is reversed
template <typename IT1, typename IT2>
constexpr auto operator-(const reverse_iterator<IT1>& a, const reverse_iterator<IT2>& b) noexcept
    -> decltype(b.base() - a.base())
{
    return b.base() - a.base();
}

template <typename IT1, typename IT2>
constexpr bool operator==(const reverse_iterator<IT1>& a, const reverse_iterator<IT2>& b) noexcept
{
    return a.base() == b.base();
}

template <typename IT1, typename IT2>
constexpr bool operator!=(const reverse_iterator<IT1>& a, const reverse_iterator<IT2>& b) noexcept
{
    return !(a == b);
}

template <typename IT1, typename IT2>
constexpr bool operator<(const reverse_iterator<IT1>& a, const reverse_iterator<IT2>& b) noexcept
{
    return a.base() > b.base();
}

template <typename IT1, typename IT2>
constexpr bool operator>(const reverse_iterator<IT1>& a, const reverse_iterator<IT2>& b) noexcept
{
    return b < a;
}

template <typename IT1, typename IT2>
constexpr bool operator<=(const reverse_iterator<IT1>& a, const reverse_iterator<IT2>& b) noexcept
{
    return !(b < a);
}

template <typename IT1, typename IT2>
constexpr bool operator>=(const reverse_iterator<IT1>& a, const reverse_iterator<IT2>& b) noexcept
{
    return !(a < b);
}

//==============================================================================

template <typename IT>
constexpr reverse_iterator<IT> make_reverse_iterator(IT it) noexcept
{
    return reverse_iterator<IT>(it);
}

//==============================================================================
// back inserter
//==============================================================================

template <typename T>
class back_insert_iterator
{
public:

    using iterator_category = std::output_iterator_tag;
    using value_type = void;
    using pointer = void;
    using reference = void;

    using container_type = T;
    using difference_type = ptrdiff_t;

    constexpr explicit back_insert_iterator(T& c) noexcept
        : m_container(mem::addressof(c))
    {}

    constexpr back_insert_iterator& operator=(const typename T::value_type& v)
    {
        append(v);
        return *this;
    }

    constexpr back_insert_iterator& operator=(typename T::value_type&& v)
    {
        append(vx::move(v));
        return *this;
    }

    VX_NO_DISCARD constexpr back_insert_iterator& operator*() noexcept
    {
        return *this;
    }

    constexpr back_insert_iterator& operator++() noexcept
    {
        return *this;
    }

    constexpr back_insert_iterator operator++(int) noexcept
    {
        return *this;
    }

private:

    // Our containers return an error when they can not grow. An output iterator has no way
    // to report it, so it is fatal, like in the constructors that take a range.
    template <typename U>
    constexpr void append(U&& v)
    {
        if constexpr (err::is_error_result<decltype(m_container->push_back(vx::forward<U>(v)))>::value)
        {
            VX_VERIFY(err::to_error(m_container->push_back(vx::forward<U>(v))) == err::none);
        }
        else
        {
            m_container->push_back(vx::forward<U>(v));
        }
    }

protected:

    T* m_container;
};

template <typename T>
VX_NO_DISCARD constexpr back_insert_iterator<T> back_inserter(T& c) noexcept
{
    return back_insert_iterator<T>(c);
}

//==============================================================================
// move iterator
//==============================================================================

template <typename IT>
class move_iterator
{
private:

    using underlying_reference = typename std::iterator_traits<IT>::reference;

public:

    using iterator_type = IT;
    using iterator_category = typename std::iterator_traits<IT>::iterator_category;
    using value_type = typename std::iterator_traits<IT>::value_type;
    using difference_type = typename std::iterator_traits<IT>::difference_type;
    using pointer = IT;
    using reference = typename traits::conditional<
        traits::is_reference<underlying_reference>::value,
        typename traits::remove_reference<underlying_reference>::type&&,
        underlying_reference>::type;

    move_iterator() = default;

    constexpr explicit move_iterator(IT it) noexcept
        : m_it(it)
    {}

    template <typename IT2, VX_REQUIRES(traits::is_convertible<const IT2&, IT>::value)>
    constexpr move_iterator(const move_iterator<IT2>& other) noexcept
        : m_it(other.base())
    {}

    constexpr iterator_type base() const noexcept
    {
        return m_it;
    }

    constexpr reference operator*() const
    {
        return static_cast<reference>(*m_it);
    }

    constexpr pointer operator->() const noexcept
    {
        return m_it;
    }

    constexpr reference operator[](difference_type n) const
    {
        return static_cast<reference>(m_it[n]);
    }

    constexpr move_iterator& operator++() noexcept
    {
        ++m_it;
        return *this;
    }

    constexpr move_iterator operator++(int) noexcept
    {
        auto tmp = *this;
        ++m_it;
        return tmp;
    }

    constexpr move_iterator& operator--() noexcept
    {
        --m_it;
        return *this;
    }

    constexpr move_iterator operator--(int) noexcept
    {
        auto tmp = *this;
        --m_it;
        return tmp;
    }

    constexpr move_iterator operator+(difference_type n) const noexcept
    {
        return move_iterator(m_it + n);
    }

    constexpr move_iterator& operator+=(difference_type n) noexcept
    {
        m_it += n;
        return *this;
    }

    constexpr move_iterator operator-(difference_type n) const noexcept
    {
        return move_iterator(m_it - n);
    }

    constexpr move_iterator& operator-=(difference_type n) noexcept
    {
        m_it -= n;
        return *this;
    }

private:

    IT m_it{};
};

//==============================================================================

template <typename IT>
constexpr move_iterator<IT> operator+(
    typename move_iterator<IT>::difference_type n,
    const move_iterator<IT>& it) noexcept
{
    return it + n;
}

template <typename IT1, typename IT2>
constexpr auto operator-(const move_iterator<IT1>& a, const move_iterator<IT2>& b) noexcept
    -> decltype(a.base() - b.base())
{
    return a.base() - b.base();
}

template <typename IT1, typename IT2>
constexpr bool operator==(const move_iterator<IT1>& a, const move_iterator<IT2>& b) noexcept
{
    return a.base() == b.base();
}

template <typename IT1, typename IT2>
constexpr bool operator!=(const move_iterator<IT1>& a, const move_iterator<IT2>& b) noexcept
{
    return !(a == b);
}

template <typename IT1, typename IT2>
constexpr bool operator<(const move_iterator<IT1>& a, const move_iterator<IT2>& b) noexcept
{
    return a.base() < b.base();
}

template <typename IT1, typename IT2>
constexpr bool operator>(const move_iterator<IT1>& a, const move_iterator<IT2>& b) noexcept
{
    return b < a;
}

template <typename IT1, typename IT2>
constexpr bool operator<=(const move_iterator<IT1>& a, const move_iterator<IT2>& b) noexcept
{
    return !(b < a);
}

template <typename IT1, typename IT2>
constexpr bool operator>=(const move_iterator<IT1>& a, const move_iterator<IT2>& b) noexcept
{
    return !(a < b);
}

//==============================================================================

template <typename IT>
constexpr move_iterator<IT> make_move_iterator(IT it) noexcept
{
    return move_iterator<IT>(it);
}

//==============================================================================
// begin/end
//==============================================================================

using std::begin;
using std::cbegin;

using std::cend;
using std::end;

using std::crbegin;
using std::rbegin;

using std::crend;
using std::rend;

//==============================================================================
// advance
//==============================================================================

using std::advance;

//==============================================================================
// distance
//==============================================================================

using std::distance;

//==============================================================================
// next
//==============================================================================

using std::next;

//==============================================================================
// prev
//==============================================================================

using std::prev;

//==============================================================================
// unwrap
//==============================================================================
// Contiguous iterators -> raw pointer, others unchanged. For code that does the
// same with both, but should see a pointer when there is one. Asks the trait and
// does not look for .ptr(): reverse iterators have one too, but walk the other way.
// (mem::to_address is for the address of one element. It takes any iterator, also one
// of a list, where the pointer can not be used to get to the next element.)
//==============================================================================

template <typename IT, VX_REQUIRES(traits::is_contiguous_iterator<IT>::value)>
constexpr auto unwrap(IT it) noexcept
{
    return mem::to_address(it);
}

template <typename IT, VX_REQUIRES(!traits::is_contiguous_iterator<IT>::value)>
constexpr IT unwrap(IT it) noexcept
{
    return it;
}

//==============================================================================
// rewrap
//==============================================================================
// The way back: the iterator like `it` at the position `p`, where p comes from
// unwrap(it) or from an iterator of the same range.
//==============================================================================

template <typename IT, typename P, VX_REQUIRES(traits::is_contiguous_iterator<IT>::value)>
constexpr IT rewrap(IT it, P p)
{
    return it + static_cast<traits::iter_difference_t<IT>>(p - mem::to_address(it));
}

template <typename IT, VX_REQUIRES(!traits::is_contiguous_iterator<IT>::value)>
constexpr IT rewrap(IT, IT p)
{
    return p;
}

//==============================================================================
// iter swap
//==============================================================================

template <typename IT1, typename IT2>
constexpr void iter_swap(IT1 a, IT2 b)
{
    using vx::swap;
    swap(*a, *b);
}

//==============================================================================
// helpers
//==============================================================================

namespace detail {

// clang-format off
template <typename IT1, typename IT2, bool IsPointerRange =
    (traits::is_pointer<IT1>::value && traits::is_pointer<IT2>::value) ||
    (traits::is_random_access_iterator<IT1>::value && traits::is_random_access_iterator<IT2>::value)>
// clang-format on
struct assert_valid_iterator_range_impl
{
    static constexpr bool apply(const IT1&, const IT2&)
    {
        return true;
    }
};

template <typename IT1, typename IT2>
struct assert_valid_iterator_range_impl<IT1, IT2, true>
{
    static constexpr bool apply(const IT1& first, const IT2& last)
    {
        // transposed pointer range
        return first <= last;
    }
};

template <typename IT1, typename IT2>
constexpr bool assert_valid_iterator_range(const IT1& first, const IT2& last)
{
    return assert_valid_iterator_range_impl<IT1, IT2>::apply(first, last);
}

//==============================================================================

#define VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last) \
    VX_ASSERT(::vx::detail::assert_valid_iterator_range((first), (last)))

} // namespace detail

} // namespace vx
