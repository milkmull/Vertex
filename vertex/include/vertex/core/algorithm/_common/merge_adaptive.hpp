#pragma once

#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/algorithm/binary_search.hpp"
#include "vertex/core/algorithm/copy.hpp"
#include "vertex/core/algorithm/lifetime.hpp"
#include "vertex/core/algorithm/reorder.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"

namespace vx {
namespace range {
namespace detail {

// Merges the sorted halves [first, mid) and [mid, last) in place.
// len1/len2 are their lengths; buf has room for `cap` objects.
//   - the smaller half fits the buffer: move it out, merge back (O(n))
//   - otherwise: split the larger half at its middle, binary search the cut in
//     the other half, rotate, recurse (allocation-free, O(n log n))
template <typename IT, typename T, typename Compare>
void merge_adaptive(IT first, IT mid, IT last, size_t len1, size_t len2, T* buf, size_t cap, Compare comp)
{
    if (len1 == 0 || len2 == 0)
    {
        return;
    }

    if (len1 <= len2 && len1 <= cap)
    {
        T* const buf_end = range::move_uninitialized(buf, first, mid);
        T* b = buf;

        while (b != buf_end && mid != last)
        {
            if (comp(*mid, *b))
            {
                *first = vx::move(*mid);
                ++mid;
            }
            else
            {
                *first = vx::move(*b);
                ++b;
            }

            ++first;
        }

        range::move(first, b, buf_end); // leftover buffer; leftover right half is already in place
        range::destroy(buf, buf_end);
        return;
    }

    if (len2 <= cap)
    {
        T* const buf_end = range::move_uninitialized(buf, mid, last);
        T* b = buf_end;
        IT out = last;

        while (b != buf && mid != first)
        {
            --out;

            if (comp(*(b - 1), *(mid - 1)))
            {
                --mid;
                *out = vx::move(*mid);
            }
            else
            {
                --b;
                *out = vx::move(*b);
            }
        }

        range::move_backward(out, buf, b); // leftover buffer; leftover left half is already in place
        range::destroy(buf, buf_end);
        return;
    }

    if (len1 + len2 == 2) // one element each, no buffer: swap if out of order
    {
        if (comp(*mid, *first))
        {
            vx::iter_swap(first, mid);
        }
        return;
    }

    IT cut1;
    IT cut2;
    size_t d1;
    size_t d2;

    if (len1 > len2)
    {
        d1 = len1 / 2;
        cut1 = first + static_cast<traits::iter_difference_t<IT>>(d1);
        cut2 = range::lower_bound(mid, last, *cut1, comp);
        d2 = static_cast<size_t>(cut2 - mid);
    }
    else
    {
        d2 = len2 / 2;
        cut2 = mid + static_cast<traits::iter_difference_t<IT>>(d2);
        cut1 = range::upper_bound(first, mid, *cut2, comp);
        d1 = static_cast<size_t>(cut1 - first);
    }

    const IT new_mid = range::rotate(cut1, mid, cut2);
    detail::merge_adaptive(first, cut1, new_mid, d1, d2, buf, cap, comp);
    detail::merge_adaptive(new_mid, cut2, last, len1 - d1, len2 - d2, buf, cap, comp);
}

} // namespace detail
} // namespace range
} // namespace vx
