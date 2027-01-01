#pragma once

#include "vertex/core/algorithm/_common/merge_adaptive.hpp"
#include "vertex/core/algorithm/_common/temp_buffer.hpp"
#include "vertex/core/algorithm/binary_search.hpp"
#include "vertex/core/algorithm/copy.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace range {

// Stable: on ties the element from the first range goes first.
template <typename OUT, typename IT1, typename IT2, typename Compare, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr OUT merge(OUT dst, IT1 first1, IT1 last1, IT2 first2, IT2 last2, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

    auto it1 = vx::unwrap(first1);
    auto it2 = vx::unwrap(first2);
    const auto end1 = vx::unwrap(last1);
    const auto end2 = vx::unwrap(last2);
    auto out = vx::unwrap(dst);

    while (it1 != end1 && it2 != end2)
    {
        if (comp(*it2, *it1))
        {
            *out = *it2;
            ++it2;
        }
        else
        {
            *out = *it1;
            ++it1;
        }

        ++out;
    }

    // whichever tail is left goes through copy (memmove for trivial types)
    out = range::copy(out, it1, end1);
    return vx::rewrap(dst, range::copy(out, it2, end2));
}

template <typename OUT, typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr OUT merge(OUT dst, IT1 first1, IT1 last1, IT2 first2, IT2 last2)
{
    return range::merge(dst, first1, last1, first2, last2, vx::less<>{});
}

#define VX_DETAIL_ASSERT_SORTED_RANGE(first, last, comp) \
    VX_ASSERT(::vx::range::is_sorted((first), (last), (comp)))

// Merges the sorted ranges [first, middle) and [middle, last) in place. Stable.
template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
void inplace_merge(IT first, IT middle, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, middle);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(middle, last);
    //VX_DETAIL_ASSERT_SORTED_RANGE(first, middle, comp);
    //VX_DETAIL_ASSERT_SORTED_RANGE(middle, last, comp);

    if (first == middle || middle == last) // needed: *middle / *(middle - 1) are read below
    {
        return;
    }

    // Trim what is already in place: the left prefix <= *middle and the right
    // suffix >= the left maximum. Shrinks the work and the buffer.
    first = range::upper_bound(first, middle, *middle, comp);
    last = range::lower_bound(middle, last, *(middle - 1), comp);

    if (first == middle || middle == last)
    {
        return;
    }

    using T = typename traits::value_type<IT>::type;

    const size_t len1 = static_cast<size_t>(middle - first);
    const size_t len2 = static_cast<size_t>(last - middle);

    detail::temp_buffer<T> buf(len1 < len2 ? len1 : len2);
    detail::merge_adaptive(first, middle, last, len1, len2, buf.ptr, buf.cap, comp);
}

#undef VX_DETAIL_ASSERT_SORTED_RANGE

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
void inplace_merge(IT first, IT middle, IT last)
{
    range::inplace_merge(first, middle, last, vx::less<>{});
}

template <typename OUT, typename IT1, typename IT2, typename Compare, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr OUT set_union(OUT dst, IT1 first1, IT1 last1, IT2 first2, IT2 last2, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

    auto it1 = vx::unwrap(first1);
    auto it2 = vx::unwrap(first2);
    const auto end1 = vx::unwrap(last1);
    const auto end2 = vx::unwrap(last2);
    auto out = vx::unwrap(dst);

    while (it1 != end1 && it2 != end2)
    {
        if (comp(*it1, *it2))
        {
            *out = *it1;
            ++it1;
        }
        else if (comp(*it2, *it1))
        {
            *out = *it2;
            ++it2;
        }
        else // equivalent: emit one, drop the other
        {
            *out = *it1;
            ++it1;
            ++it2;
        }

        ++out;
    }

    out = range::copy(out, it1, end1);
    return vx::rewrap(dst, range::copy(out, it2, end2));
}

template <typename OUT, typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr OUT set_union(OUT dst, IT1 first1, IT1 last1, IT2 first2, IT2 last2)
{
    return range::set_union(dst, first1, last1, first2, last2, vx::less<>{});
}

template <typename OUT, typename IT1, typename IT2, typename Compare, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr OUT set_intersection(OUT dst, IT1 first1, IT1 last1, IT2 first2, IT2 last2, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

    auto it1 = vx::unwrap(first1);
    auto it2 = vx::unwrap(first2);
    const auto end1 = vx::unwrap(last1);
    const auto end2 = vx::unwrap(last2);
    auto out = vx::unwrap(dst);

    while (it1 != end1 && it2 != end2)
    {
        if (comp(*it1, *it2))
        {
            ++it1;
        }
        else if (comp(*it2, *it1))
        {
            ++it2;
        }
        else
        {
            *out = *it1;
            ++out;
            ++it1;
            ++it2;
        }
    }

    return vx::rewrap(dst, out);
}

template <typename OUT, typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr OUT set_intersection(OUT dst, IT1 first1, IT1 last1, IT2 first2, IT2 last2)
{
    return range::set_intersection(dst, first1, last1, first2, last2, vx::less<>{});
}

// Elements of range 1 that are not in range 2.
template <typename OUT, typename IT1, typename IT2, typename Compare, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr OUT set_difference(OUT dst, IT1 first1, IT1 last1, IT2 first2, IT2 last2, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

    auto it1 = vx::unwrap(first1);
    auto it2 = vx::unwrap(first2);
    const auto end1 = vx::unwrap(last1);
    const auto end2 = vx::unwrap(last2);
    auto out = vx::unwrap(dst);

    while (it1 != end1 && it2 != end2)
    {
        if (comp(*it1, *it2))
        {
            *out = *it1;
            ++out;
            ++it1;
        }
        else if (comp(*it2, *it1))
        {
            ++it2;
        }
        else
        {
            ++it1;
            ++it2;
        }
    }

    return vx::rewrap(dst, range::copy(out, it1, end1));
}

template <typename OUT, typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr OUT set_difference(OUT dst, IT1 first1, IT1 last1, IT2 first2, IT2 last2)
{
    return range::set_difference(dst, first1, last1, first2, last2, vx::less<>{});
}

} // namespace range
} // namespace vx
