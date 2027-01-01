#pragma once

#include "vertex/core/algorithm/_common/copy_if_scalar.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace range {

template <typename IT, typename U, typename V, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr void replace(IT first, IT last, const U& old_value, const V& new_value)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    auto it = vx::unwrap(first);
    const auto end = vx::unwrap(last);

    // copies if they are cheap: they could be elements of the range
    const detail::copy_if_scalar<U> old_copy = old_value;
    const detail::copy_if_scalar<V> new_copy = new_value;

    for (; it != end; ++it)
    {
        if (*it == old_copy)
        {
            *it = new_copy;
        }
    }
}

template <typename T, typename U, typename V>
constexpr void replace(T* ptr, size_t num, const U& old_value, const V& new_value)
{
    range::replace(ptr, ptr + num, old_value, new_value);
}

template <typename IT, typename Pred, typename V, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr void replace_if(IT first, IT last, Pred pred, const V& new_value)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    auto it = vx::unwrap(first);
    const auto end = vx::unwrap(last);
    const detail::copy_if_scalar<V> new_copy = new_value;

    for (; it != end; ++it)
    {
        if (pred(*it))
        {
            *it = new_copy;
        }
    }
}

template <typename T, typename Pred, typename V>
constexpr void replace_if(T* ptr, size_t num, Pred pred, const V& new_value)
{
    range::replace_if(ptr, ptr + num, pred, new_value);
}

// Calls fn on every element. Returns fn so stateful functors can be read back.
template <typename T, typename Fn>
constexpr Fn for_each(T* ptr, size_t num, Fn fn)
{
    for (T* const last = ptr + num; ptr != last; ++ptr)
    {
        fn(*ptr);
    }

    return fn;
}

template <typename IT, typename Fn, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr Fn for_each(IT first, IT last, Fn fn)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    auto it = vx::unwrap(first);
    const auto end = vx::unwrap(last);

    for (; it != end; ++it)
    {
        fn(*it);
    }

    return fn;
}

// Iterator + count. Returns first advanced by count (as std::for_each_n does).
template <typename IT, typename Fn, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT for_each_n(IT first, size_t num, Fn fn)
{
    for (; 0 < num; --num, ++first)
    {
        fn(*first);
    }

    return first;
}

// dst[i] = fn(src[i]). dst may equal src (in-place), but must not partially
// overlap it. Returns dst + num.
template <typename T, typename U, typename Fn>
constexpr T* transform(T* dst, const U* src, size_t num, Fn fn)
{
    for (size_t i = 0; i < num; ++i)
    {
        dst[i] = fn(src[i]);
    }

    return dst + num;
}

// dst[i] = fn(a[i], b[i])
template <typename T, typename U, typename V, typename Fn>
constexpr T* transform(T* dst, const U* a, const V* b, size_t num, Fn fn)
{
    for (size_t i = 0; i < num; ++i)
    {
        dst[i] = fn(a[i], b[i]);
    }

    return dst + num;
}

// Returns dst advanced by the number of elements written.
template <typename IT1, typename IT2, typename Fn, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 transform(IT1 dst, IT2 first, IT2 last, Fn fn)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    auto it = vx::unwrap(first);
    const auto end = vx::unwrap(last);
    auto out = vx::unwrap(dst);

    for (; it != end; ++it, ++out)
    {
        *out = fn(*it);
    }

    return vx::rewrap(dst, out);
}

template <typename IT1, typename IT2, typename IT3, typename Fn, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value && traits::is_iterator<IT3>::value))>
constexpr IT1 transform(IT1 dst, IT2 first1, IT2 last1, IT3 first2, Fn fn)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);

    auto it1 = vx::unwrap(first1);
    const auto end1 = vx::unwrap(last1);
    auto it2 = vx::unwrap(first2);
    auto out = vx::unwrap(dst);

    for (; it1 != end1; ++it1, ++it2, ++out)
    {
        *out = fn(*it1, *it2);
    }

    return vx::rewrap(dst, out);
}

} // namespace range
} // namespace vx
