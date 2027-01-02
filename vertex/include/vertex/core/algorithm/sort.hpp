#pragma once

#include "vertex/base/bit.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/value_type.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/core/algorithm/_common/heap_pop_to.hpp"
#include "vertex/core/algorithm/_common/make_heap_impl.hpp"
#include "vertex/core/algorithm/_common/merge_adaptive.hpp"
#include "vertex/core/algorithm/_common/sort_heap_impl.hpp"
#include "vertex/core/algorithm/_common/temp_buffer.hpp"
#include "vertex/core/algorithm/copy.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace range {
namespace detail {

// How many times introsort may split before it changes to heap sort: 2 * floor(log2(n)),
// or 0 when n is 0 (n | 1 does not change the result for any other n).
constexpr size_t sort_depth_limit(size_t n) noexcept
{
    return 2 * static_cast<size_t>(bit::log2_floor(n | 1));
}

// Puts the (middle - first) smallest elements of [first, last) in a heap at
// the front (the largest of them at first).
template <typename IT, typename Compare>
constexpr void heap_select(IT first, IT middle, IT last, Compare comp)
{
    const size_t len = static_cast<size_t>(middle - first);

    if (len == 0) // needed: *first is read below
    {
        return;
    }

    detail::make_heap_impl(first, len, comp);

    for (IT it = middle; it < last; ++it)
    {
        if (comp(*it, *first))
        {
            detail::heap_pop_to(first, len, it, comp);
        }
    }
}

// `last` has a smaller-or-equal element somewhere before it.
template <typename IT, typename Compare>
constexpr void unguarded_linear_insert(IT last, Compare comp)
{
    using T = typename traits::value_type<IT>::type;

    T value = vx::move(*last);
    IT prev = last;
    --prev;

    while (comp(value, *prev))
    {
        *last = vx::move(*prev);
        last = prev;
        --prev;
    }

    *last = vx::move(value);
}

// Stable. An element smaller than everything so far shifts the whole prefix
// with one move_backward (memmove for trivial types).
template <typename IT, typename Compare>
constexpr void insertion_sort(IT first, IT last, Compare comp)
{
    using T = typename traits::value_type<IT>::type;

    if (first == last) // needed: ++i below must not pass last
    {
        return;
    }

    for (IT i = first; ++i != last;)
    {
        if (comp(*i, *first))
        {
            T value = vx::move(*i);
            range::move_backward(i + 1, first, i);
            *first = vx::move(value);
        }
        else
        {
            detail::unguarded_linear_insert(i, comp);
        }
    }
}

constexpr size_t sort_threshold = 16;

template <typename IT, typename T, typename Compare>
void stable_sort_rec(IT first, IT last, T* buf, size_t cap, Compare comp)
{
    const size_t len = static_cast<size_t>(last - first);

    if (len <= sort_threshold)
    {
        detail::insertion_sort(first, last, comp);
        return;
    }

    const size_t half = len / 2;
    const IT mid = first + static_cast<traits::iter_difference_t<IT>>(half);

    detail::stable_sort_rec(first, mid, buf, cap, comp);
    detail::stable_sort_rec(mid, last, buf, cap, comp);

    if (comp(*mid, *(mid - 1))) // skip the merge when the halves are already in order
    {
        detail::merge_adaptive(first, mid, last, half, len - half, buf, cap, comp);
    }
}

template <typename IT, typename Compare>
void stable_sort_impl(IT first, IT last, Compare comp)
{
    using T = typename traits::value_type<IT>::type;

    const size_t len = static_cast<size_t>(last - first);

    if (len <= sort_threshold) // no buffer needed
    {
        detail::insertion_sort(first, last, comp);
        return;
    }

    detail::temp_buffer<T> buf(len / 2); // the smaller half of any merge is <= len / 2
    detail::stable_sort_rec(first, last, buf.ptr, buf.cap, comp);
}


} // namespace detail

// cheap check only: nothing may compare less than itself
#define VX_DETAIL_ASSERT_STRICT_WEAK(first, last, comp) \
    for (auto it_ = (first); it_ != (last); ++it_) \
    VX_ASSERT(!(comp)(*it_, *it_))

// Stable merge sort (top-down, insertion sort below 16 elements).
template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
void stable_sort(IT first, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
    VX_DETAIL_ASSERT_STRICT_WEAK(first, last, comp);
    detail::stable_sort_impl(vx::unwrap(first), vx::unwrap(last), comp);
}

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
void stable_sort(IT first, IT last)
{
    range::stable_sort(first, last, vx::less<>{});
}

template <typename T, typename Compare>
void stable_sort(T* ptr, size_t n, Compare comp)
{
    range::stable_sort(ptr, ptr + n, comp);
}

template <typename T>
void stable_sort(T* ptr, size_t n)
{
    range::stable_sort(ptr, ptr + n, vx::less<>{});
}

namespace detail {

template <typename IT, typename Compare>
constexpr void unguarded_insertion_sort(IT first, IT last, Compare comp)
{
    for (; first != last; ++first)
    {
        detail::unguarded_linear_insert(first, comp);
    }
}

template <typename IT, typename Compare>
constexpr void final_insertion_sort(IT first, IT last, Compare comp)
{
    if (static_cast<size_t>(last - first) > sort_threshold)
    {
        detail::insertion_sort(first, first + sort_threshold, comp);
        detail::unguarded_insertion_sort(first + sort_threshold, last, comp);
    }
    else
    {
        detail::insertion_sort(first, last, comp);
    }
}

// Swaps the median of *a, *b, *c into *result.
template <typename IT, typename Compare>
constexpr void move_median_to_first(IT result, IT a, IT b, IT c, Compare comp)
{
    if (comp(*a, *b))
    {
        if (comp(*b, *c))
        {
            vx::iter_swap(result, b);
        }
        else if (comp(*a, *c))
        {
            vx::iter_swap(result, c);
        }
        else
        {
            vx::iter_swap(result, a);
        }
    }
    else if (comp(*a, *c))
    {
        vx::iter_swap(result, a);
    }
    else if (comp(*b, *c))
    {
        vx::iter_swap(result, c);
    }
    else
    {
        vx::iter_swap(result, b);
    }
}

// Hoare partition around *pivot. Needs a stopper on both sides, which the
// median-of-3 pivot provides. Returns the split point.
template <typename IT, typename Compare>
constexpr IT unguarded_partition(IT first, IT last, IT pivot, Compare comp)
{
    for (;;)
    {
        while (comp(*first, *pivot))
        {
            ++first;
        }

        --last;

        while (comp(*pivot, *last))
        {
            --last;
        }

        if (!(first < last))
        {
            return first;
        }

        vx::iter_swap(first, last);
        ++first;
    }
}

// Median-of-3 pivot moved to *first, then partition [first + 1, last).
template <typename IT, typename Compare>
constexpr IT unguarded_partition_pivot(IT first, IT last, Compare comp)
{
    const IT mid = first + (last - first) / 2;
    detail::move_median_to_first(first, first + 1, mid, last - 1, comp);
    return detail::unguarded_partition(first + 1, last, first, comp);
}

template <typename IT, typename Compare>
constexpr void introsort_loop(IT first, IT last, size_t depth, Compare comp)
{
    while (static_cast<size_t>(last - first) > sort_threshold)
    {
        if (depth == 0)
        {
            const size_t n = static_cast<size_t>(last - first);
            detail::make_heap_impl(first, n, comp);
            detail::sort_heap_impl(first, n, comp);
            return;
        }

        --depth;
        const IT cut = detail::unguarded_partition_pivot(first, last, comp);
        detail::introsort_loop(cut, last, depth, comp);
        last = cut;
    }
}

template <typename IT, typename Compare>
constexpr void sort_impl(IT first, IT last, Compare comp)
{
    detail::introsort_loop(first, last, detail::sort_depth_limit(static_cast<size_t>(last - first)), comp);
    detail::final_insertion_sort(first, last, comp);
}

template <typename IT, typename Compare>
constexpr void nth_element_impl(IT first, IT nth, IT last, Compare comp)
{
    if (nth == last) // nothing to place
    {
        return;
    }

    size_t depth = detail::sort_depth_limit(static_cast<size_t>(last - first));

    while (static_cast<size_t>(last - first) > 3)
    {
        if (depth == 0)
        {
            detail::heap_select(first, nth + 1, last, comp);
            vx::iter_swap(first, nth);
            return;
        }

        --depth;
        const IT cut = detail::unguarded_partition_pivot(first, last, comp);

        if (cut <= nth)
        {
            first = cut;
        }
        else
        {
            last = cut;
        }
    }

    detail::insertion_sort(first, last, comp);
}

} // namespace detail

template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void sort(IT first, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
    VX_DETAIL_ASSERT_STRICT_WEAK(first, last, comp);
    detail::sort_impl(vx::unwrap(first), vx::unwrap(last), comp);
}

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void sort(IT first, IT last)
{
    range::sort(first, last, vx::less<>{});
}

template <typename T, typename Compare>
constexpr void sort(T* ptr, size_t n, Compare comp)
{
    range::sort(ptr, ptr + n, comp);
}

template <typename T>
constexpr void sort(T* ptr, size_t n)
{
    range::sort(ptr, ptr + n, vx::less<>{});
}

// Sorts [first, middle) with the smallest elements; the rest is unspecified.
template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void partial_sort(IT first, IT middle, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, middle);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(middle, last);
    VX_DETAIL_ASSERT_STRICT_WEAK(first, last, comp);

    const auto f = vx::unwrap(first);
    detail::heap_select(f, f + (middle - first), f + (last - first), comp);
    detail::sort_heap_impl(f, static_cast<size_t>(middle - first), comp);
}

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void partial_sort(IT first, IT middle, IT last)
{
    range::partial_sort(first, middle, last, vx::less<>{});
}

// Introselect. Afterwards *nth is what a full sort would put there, nothing
// after it is smaller and nothing before it is larger.
template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void nth_element(IT first, IT nth, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, nth);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(nth, last);
    VX_DETAIL_ASSERT_STRICT_WEAK(first, last, comp);

    const auto f = vx::unwrap(first);
    detail::nth_element_impl(f, f + (nth - first), f + (last - first), comp);
}

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void nth_element(IT first, IT nth, IT last)
{
    range::nth_element(first, nth, last, vx::less<>{});
}

template <typename T, typename Compare>
constexpr bool is_sorted(const T* ptr, size_t n, Compare comp)
{
    if (n == 0) // needed: ++next below must not pass last
    {
        return true;
    }

    const T* const last = ptr + n;
    for (const T* next = ptr; ++next != last; ++ptr)
    {
        if (comp(*next, *ptr))
        {
            return false;
        }
    }

    return true;
}

template <typename IT, typename Compare, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr bool is_sorted(IT first, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr (traits::is_contiguous_iterator<IT>::value)
    {
        return range::is_sorted(vx::unwrap(first), static_cast<size_t>(vx::distance(first, last)), comp);
    }

    if (first == last) // needed: ++next below must not pass last
    {
        return true;
    }

    for (IT next = first; ++next != last; ++first)
    {
        if (comp(*next, *first))
        {
            return false;
        }
    }

    return true;
}

template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr bool is_sorted(IT first, IT last)
{
    return range::is_sorted(first, last, vx::less<>{});
}

template <typename T>
constexpr bool is_sorted(const T* ptr, size_t n)
{
    return range::is_sorted(ptr, n, vx::less<>{});
}

#undef VX_DETAIL_ASSERT_STRICT_WEAK

} // namespace range
} // namespace vx
