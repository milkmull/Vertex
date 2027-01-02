#pragma once

#include "vertex/base/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace range {
namespace detail {

// First position in [first, first + n) where pred is false. pred must be
// true for a prefix of the range and false for the rest.
template <typename IT, typename Pred>
constexpr IT partition_point_n(IT first, size_t n, Pred pred)
{
    if constexpr (traits::is_random_access_iterator<IT>::value)
    {
        while (n > 1)
        {
            const size_t half = n / 2;
            first += pred(*(first + static_cast<traits::iter_difference_t<IT>>(half - 1))) ? static_cast<traits::iter_difference_t<IT>>(half) : 0;
            n -= half;
        }

        return first + static_cast<size_t>(n != 0 && pred(*first));
    }
    else
    {
        while (n > 0)
        {
            const size_t half = n / 2;
            IT mid = first;
            vx::advance(mid, half);

            if (pred(*mid))
            {
                first = ++mid;
                n -= half + 1;
            }
            else
            {
                n = half;
            }
        }

        return first;
    }
}

} // namespace detail

// First element for which !comp(element, value), or last.
template <typename T, typename U, typename Compare>
constexpr T* lower_bound(T* ptr, size_t n, const U& value, Compare comp)
{
    return detail::partition_point_n(ptr, n, [&](const auto& e)
        { return comp(e, value); });
}

template <typename T, typename U>
constexpr T* lower_bound(T* ptr, size_t n, const U& value)
{
    return range::lower_bound(ptr, n, value, vx::less<>{});
}

template <typename IT, typename U, typename Compare, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT lower_bound(IT first, IT last, const U& value, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
    return detail::partition_point_n(first, static_cast<size_t>(vx::distance(first, last)), [&](const auto& e)
        { return comp(e, value); });
}

template <typename IT, typename U, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT lower_bound(IT first, IT last, const U& value)
{
    return range::lower_bound(first, last, value, vx::less<>{});
}

// First element for which comp(value, element), or last.
template <typename T, typename U, typename Compare>
constexpr T* upper_bound(T* ptr, size_t n, const U& value, Compare comp)
{
    return detail::partition_point_n(ptr, n, [&](const auto& e)
        { return !comp(value, e); });
}

template <typename T, typename U>
constexpr T* upper_bound(T* ptr, size_t n, const U& value)
{
    return range::upper_bound(ptr, n, value, vx::less<>{});
}

template <typename IT, typename U, typename Compare, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT upper_bound(IT first, IT last, const U& value, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
    return detail::partition_point_n(first, static_cast<size_t>(vx::distance(first, last)), [&](const auto& e)
        { return !comp(value, e); });
}

template <typename IT, typename U, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT upper_bound(IT first, IT last, const U& value)
{
    return range::upper_bound(first, last, value, vx::less<>{});
}

template <typename T>
struct equal_range_result
{
    T lower_bound;
    T upper_bound;
};

// [lower_bound, upper_bound)
template <typename T, typename U, typename Compare>
constexpr equal_range_result<T*> equal_range(T* ptr, size_t n, const U& value, Compare comp)
{
    T* const lo = range::lower_bound(ptr, n, value, comp);
    return equal_range_result<T*>{ lo, range::upper_bound(lo, n - static_cast<size_t>(lo - ptr), value, comp) };
}

template <typename T, typename U>
constexpr equal_range_result<T*> equal_range(T* ptr, size_t n, const U& value)
{
    return range::equal_range(ptr, n, value, vx::less<>{});
}

template <typename IT, typename U, typename Compare, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr equal_range_result<IT> equal_range(IT first, IT last, const U& value, Compare comp)
{
    const IT lo = range::lower_bound(first, last, value, comp);
    return equal_range_result<IT>{ lo, range::upper_bound(lo, last, value, comp) };
}

template <typename IT, typename U, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr equal_range_result<IT> equal_range(IT first, IT last, const U& value)
{
    return range::equal_range(first, last, value, vx::less<>{});
}

template <typename T, typename U, typename Compare>
constexpr bool binary_search(const T* ptr, size_t n, const U& value, Compare comp)
{
    const T* const it = range::lower_bound(ptr, n, value, comp);
    return it != ptr + n && !comp(value, *it);
}

template <typename T, typename U>
constexpr bool binary_search(const T* ptr, size_t n, const U& value)
{
    return range::binary_search(ptr, n, value, vx::less<>{});
}

template <typename IT, typename U, typename Compare, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr bool binary_search(IT first, IT last, const U& value, Compare comp)
{
    const IT it = range::lower_bound(first, last, value, comp);
    return it != last && !comp(value, *it);
}

template <typename IT, typename U, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr bool binary_search(IT first, IT last, const U& value)
{
    return range::binary_search(first, last, value, vx::less<>{});
}

// First element for which pred is false. pred must be true for a prefix.
template <typename T, typename Pred>
constexpr T* partition_point(T* ptr, size_t n, Pred pred)
{
    return detail::partition_point_n(ptr, n, pred);
}

template <typename IT, typename Pred, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT partition_point(IT first, IT last, Pred pred)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
    return detail::partition_point_n(first, static_cast<size_t>(vx::distance(first, last)), pred);
}

} // namespace range
} // namespace vx
