#pragma once

#include <iterator>

#include "vertex/config/attributes.hpp"
#include "vertex/core/addressof.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_assignable.hpp"
#include "vertex/core/traits/is_base_of.hpp"
#include "vertex/core/traits/is_convertible.hpp"
#include "vertex/core/traits/is_object.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_cv_ref.hpp"
#include "vertex/core/types.hpp"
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

    explicit reverse_iterator(IT it) noexcept
        : m_it(it)
    {}

    template <typename IT2, VX_REQUIRES(traits::is_convertible<const IT2&, IT>::value)>
    reverse_iterator(const reverse_iterator<IT2>& other) noexcept
        : m_it(other.base())
    {}

    template <typename IT2, VX_REQUIRES(traits::is_assignable<IT&, const IT2&>::value)>
    reverse_iterator& operator=(const reverse_iterator<IT2>& other) noexcept
    {
        m_it = other.base();
        return *this;
    }

    iterator_type base() const noexcept
    {
        return m_it;
    }

    reference operator*() const
    {
        IT tmp = m_it;
        return *--tmp;
    }

    pointer operator->() const
    {
        return mem::addressof(operator*());
    }

    reference operator[](difference_type n) const
    {
        return *(*this + n);
    }

    reverse_iterator& operator++() noexcept
    {
        --m_it;
        return *this;
    }

    reverse_iterator operator++(int) noexcept
    {
        auto tmp = *this;
        --m_it;
        return tmp;
    }

    reverse_iterator& operator--() noexcept
    {
        ++m_it;
        return *this;
    }

    reverse_iterator operator--(int) noexcept
    {
        auto tmp = *this;
        ++m_it;
        return tmp;
    }

    reverse_iterator operator+(difference_type n) const noexcept
    {
        return reverse_iterator(m_it - n);
    }

    reverse_iterator& operator+=(difference_type n) noexcept
    {
        m_it -= n;
        return *this;
    }

    reverse_iterator operator-(difference_type n) const noexcept
    {
        return reverse_iterator(m_it + n);
    }

    reverse_iterator& operator-=(difference_type n) noexcept
    {
        m_it += n;
        return *this;
    }

private:

    IT m_it{};
};

//==============================================================================

template <typename IT>
reverse_iterator<IT> operator+(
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
reverse_iterator<IT> make_reverse_iterator(IT it) noexcept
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

    using m_container_type = T;
    using difference_type = ptrdiff_t;

    constexpr explicit back_insert_iterator(T& c) noexcept
        : m_container(mem::addressof(c))
    {}

    constexpr back_insert_iterator& operator=(const typename T::value_type& v)
    {
        m_container->push_back(v);
        return *this;
    }

    constexpr back_insert_iterator& operator=(typename T::value_type&& v)
    {
        m_container->push_back(vx::move(v));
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

    explicit move_iterator(IT it) noexcept
        : m_it(it)
    {}

    template <typename IT2, VX_REQUIRES(traits::is_convertible<const IT2&, IT>::value)>
    move_iterator(const move_iterator<IT2>& other) noexcept
        : m_it(other.base())
    {}

    iterator_type base() const noexcept
    {
        return m_it;
    }

    reference operator*() const
    {
        return static_cast<reference>(*m_it);
    }

    pointer operator->() const noexcept
    {
        return m_it;
    }

    reference operator[](difference_type n) const
    {
        return static_cast<reference>(m_it[n]);
    }

    move_iterator& operator++() noexcept
    {
        ++m_it;
        return *this;
    }

    move_iterator operator++(int) noexcept
    {
        auto tmp = *this;
        ++m_it;
        return tmp;
    }

    move_iterator& operator--() noexcept
    {
        --m_it;
        return *this;
    }

    move_iterator operator--(int) noexcept
    {
        auto tmp = *this;
        --m_it;
        return tmp;
    }

    move_iterator operator+(difference_type n) const noexcept
    {
        return move_iterator(m_it + n);
    }

    move_iterator& operator+=(difference_type n) noexcept
    {
        m_it += n;
        return *this;
    }

    move_iterator operator-(difference_type n) const noexcept
    {
        return move_iterator(m_it - n);
    }

    move_iterator& operator-=(difference_type n) noexcept
    {
        m_it -= n;
        return *this;
    }

private:

    IT m_it;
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
// distance
//==============================================================================

using std::distance;

//==============================================================================
// next
//==============================================================================

using std::next;

//==============================================================================
// iter swap
//==============================================================================

template <typename IT1, typename IT2>
inline void iter_swap(IT1 a, IT2 b)
{
    swap(*a, *b);
}

//==============================================================================
// traits
//==============================================================================

namespace traits {

namespace detail {

struct no_iterator_traits
{};

// Class types: defer to std. Pointers: only object pointers have traits, so
// void* and function pointers never reach std::iterator_traits (a hard error
// before C++20).
template <typename T>
struct safe_iterator_traits : std::iterator_traits<T>
{};

template <typename T>
struct safe_iterator_traits<T*>
    : conditional<is_object<T>::value, std::iterator_traits<T*>, no_iterator_traits>::type
{};

} // namespace detail

template <typename T, typename = void>
struct iter_category
{};

template <typename T>
struct iter_category<T, void_t<typename detail::safe_iterator_traits<T>::iterator_category>>
{
    using type = typename detail::safe_iterator_traits<T>::iterator_category;
};

template <typename T>
using iter_category_t = typename iter_category<T>::type;

//==============================================================================

template <typename T, typename = void>
struct iter_value
{};

template <typename T>
struct iter_value<T, void_t<typename detail::safe_iterator_traits<T>::value_type>>
{
    using type = typename detail::safe_iterator_traits<T>::value_type;
};

template <typename T>
using iter_value_t = typename iter_value<T>::type;

//==============================================================================

template <typename T, typename = void>
struct iter_reference
{};

template <typename T>
struct iter_reference<T, void_t<typename detail::safe_iterator_traits<T>::reference>>
{
    using type = typename detail::safe_iterator_traits<T>::reference;
};

template <typename T>
using iter_reference_t = typename iter_reference<T>::type;

template <typename T, typename = void>
struct iter_difference
{};

//==============================================================================

template <typename T>
struct iter_difference<T, void_t<typename detail::safe_iterator_traits<T>::difference_type>>
{
    using type = typename detail::safe_iterator_traits<T>::difference_type;
};

template <typename T>
using iter_difference_t = typename iter_difference<T>::type;

//==============================================================================

template <typename T, typename = void>
struct iter_pointer
{};

template <typename T>
struct iter_pointer<T, void_t<typename detail::safe_iterator_traits<T>::pointer>>
{
    using type = typename detail::safe_iterator_traits<T>::pointer;
};

template <typename T>
using iter_pointer_t = typename iter_pointer<T>::type;

//==============================================================================
// is iterator
//==============================================================================

template <typename T, typename = void>
struct is_iterator : false_type
{};

template <typename T>
struct is_iterator<T, void_t<typename iter_category<T>::type>> : true_type
{};

//==============================================================================
// iterator categories
//==============================================================================

namespace detail {

// True if T is an iterator whose category is Tag or derives from it.
// SFINAE-friendly: false for non-iterators.
template <typename T, typename Tag, typename = void>
struct iterator_category_at_least : false_type
{};

template <typename T, typename Tag>
struct iterator_category_at_least<T, Tag, void_t<typename iter_category<T>::type>> : bool_constant<is_base_of<Tag, typename iter_category<T>::type>::value>
{};

} // namespace detail

template <typename T>
struct is_input_iterator : detail::iterator_category_at_least<T, std::input_iterator_tag>
{};

template <typename T>
struct is_forward_iterator : detail::iterator_category_at_least<T, std::forward_iterator_tag>
{};

template <typename T>
struct is_bidirectional_iterator : detail::iterator_category_at_least<T, std::bidirectional_iterator_tag>
{};

template <typename T>
struct is_random_access_iterator : detail::iterator_category_at_least<T, std::random_access_iterator_tag>
{};

//==============================================================================

// Iterator that is a class type (not a raw pointer). Useful for overloads
// where pointers get a memcpy/memmove fast path.
template <typename T>
struct is_non_pointer_iterator : bool_constant<is_iterator<T>::value && !is_pointer<typename remove_cv<T>::type>::value>
{};

//==============================================================================

// Input iterator whose value_type is exactly V. Useful for constraining
// overloads such as assign(It first, It last).
template <typename It, typename V, typename = void>
struct is_iterator_of : false_type
{};

template <typename It, typename V>
struct is_iterator_of<It, V, void_t<typename iter_value<It>::type>> : bool_constant<is_input_iterator<It>::value && is_same<typename iter_value<It>::type, V>::value>
{};

//==============================================================================
// is contiguous iterator
//==============================================================================

// True for pointers to object types. Opt in your own iterators by specializing:
// template <> struct vx::traits::is_contiguous_iterator<my_iter> : true_type {};

namespace detail {

#if defined(__cpp_lib_concepts)
template <typename T>
struct is_contiguous_iterator_impl : bool_constant<std::contiguous_iterator<T>>
{};
#else
template <typename T>
struct is_contiguous_iterator_impl : false_type
{};
#endif

template <typename T>
struct is_contiguous_iterator_impl<T*> : bool_constant<is_object<T>::value>
{};

} // namespace detail

template <typename T>
struct is_contiguous_iterator : detail::is_contiguous_iterator_impl<typename remove_cv<T>::type>
{};

//==============================================================================
// ranges (begin/end)
//==============================================================================

namespace detail {

template <typename R, typename = void>
struct begin_result
{};

template <typename R>
struct begin_result<R, void_t<decltype(begin(declval<R&>()))>>
{
    using type = decltype(begin(declval<R&>()));
};

template <typename R, typename = void>
struct end_result
{};

template <typename R>
struct end_result<R, void_t<decltype(end(declval<R&>()))>>
{
    using type = decltype(end(declval<R&>()));
};

template <typename R, typename = void>
struct is_iterable_impl : false_type
{};

// clang-format off

template <typename R>
struct is_iterable_impl<R, void_t<
    typename begin_result<R>::type,
    typename end_result<R>::type,
    decltype(*declval<typename begin_result<R>::type&>()),
    decltype(++declval<typename begin_result<R>::type&>()),
    decltype(declval<typename begin_result<R>::type&>() != declval<typename end_result<R>::type&>())>> : true_type
{};

// clang-format on

} // namespace detail

// Only references are stripped, so constness is respected:
// is_iterable<const T> requires begin() const.
template <typename R>
struct is_iterable : detail::is_iterable_impl<typename remove_reference<R>::type>
{};

//==============================================================================

template <typename R>
struct range_iterator : detail::begin_result<typename remove_reference<R>::type>
{};

template <typename R>
using range_iterator_t = typename range_iterator<R>::type;

//==============================================================================

template <typename R>
struct range_sentinel : detail::end_result<typename remove_reference<R>::type>
{};

template <typename R>
using range_sentinel_t = typename range_sentinel<R>::type;

//==============================================================================

template <typename R, typename = void>
struct range_value
{};

template <typename R>
struct range_value<R, void_t<typename range_iterator<R>::type>> : iter_value<typename range_iterator<R>::type>
{};

template <typename R>
using range_value_t = typename range_value<R>::type;

//==============================================================================

template <typename R, typename = void>
struct range_reference
{};

template <typename R>
struct range_reference<R, void_t<typename range_iterator<R>::type>> : iter_reference<typename range_iterator<R>::type>
{};

template <typename R>
using range_reference_t = typename range_reference<R>::type;

//==============================================================================

namespace detail {

template <typename R, typename = void>
struct is_random_access_iterable_impl : false_type
{};

template <typename R>
struct is_random_access_iterable_impl<R, void_t<typename range_iterator<R>::type>> : bool_constant<is_iterable<R>::value && is_random_access_iterator<typename range_iterator<R>::type>::value>
{};

} // namespace detail

template <typename R>
struct is_random_access_iterable : detail::is_random_access_iterable_impl<R>
{};

//==============================================================================
// size / data
//==============================================================================

namespace detail {

template <typename T, typename = void>
struct has_size_impl : false_type
{};

template <typename T>
struct has_size_impl<T, void_t<decltype(declval<T&>().size())>> : true_type
{};

template <typename T, std::size_t N>
struct has_size_impl<T[N], void> : true_type
{};

template <typename T, typename = void>
struct has_data_impl : false_type
{};

template <typename T>
struct has_data_impl<T, void_t<decltype(declval<T&>().data())>> : is_pointer<decltype(declval<T&>().data())>
{};

template <typename T, std::size_t N>
struct has_data_impl<T[N], void> : true_type
{};

} // namespace detail

// Member size(), or a bounded array.
template <typename T>
struct has_size : detail::has_size_impl<typename remove_reference<T>::type>
{};

// Member data() returning a pointer, or a bounded array.
template <typename T>
struct has_data : detail::has_data_impl<typename remove_reference<T>::type>
{};

template <typename T>
struct has_data_and_size : bool_constant<has_data<T>::value && has_size<T>::value>
{};

} // namespace traits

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
