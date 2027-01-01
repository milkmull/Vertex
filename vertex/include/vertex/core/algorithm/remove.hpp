#pragma once

#include "vertex/core/algorithm/find.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {

// Moves every element that is NOT equal to `value` toward the front,
// preserving their order. Returns the new logical end.
// Elements in [returned end, ptr + num) are valid but unspecified
// (moved-from); nothing is destroyed.
template <typename T, typename U>
constexpr T* remove(T* ptr, size_t num, const U& value)
{
    T* const last = ptr + num;

    // skip the untouched prefix (memchr path for byte types)
    T* dst = range::find(ptr, num, value);

    // Starting at dst (which matches `value`) re-tests one element but makes
    // the "nothing found" case an empty loop.
    for (T* src = dst; src != last; ++src)
    {
        if (!(*src == value))
        {
            *dst = vx::move(*src);
            ++dst;
        }
    }

    return dst;
}

// Forward iterators are enough.
template <typename IT, typename U, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT remove(IT first, IT last, const U& value)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr (traits::is_contiguous_iterator<IT>::value)
    {
        return vx::rewrap(first, range::remove(vx::unwrap(first), static_cast<size_t>(vx::distance(first, last)), value));
    }

    first = range::find(first, last, value);

    for (IT src = first; src != last; ++src)
    {
        if (!(*src == value))
        {
            *first = vx::move(*src);
            ++first;
        }
    }

    return first;
}

// Drops elements for which pred returns true.
template <typename T, typename Pred>
constexpr T* remove_if(T* ptr, size_t num, Pred pred)
{
    T* const last = ptr + num;
    T* dst = range::find_if(ptr, num, pred);

    // needed: dst + 1 would pass last. (Not folded into the loop like
    // remove() so pred still runs exactly once per element.)
    if (dst == last)
    {
        return last;
    }

    for (T* src = dst + 1; src != last; ++src)
    {
        if (!pred(*src))
        {
            *dst = vx::move(*src);
            ++dst;
        }
    }

    return dst;
}

template <typename IT, typename Pred, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT remove_if(IT first, IT last, Pred pred)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr (traits::is_contiguous_iterator<IT>::value)
    {
        return vx::rewrap(first, range::remove_if(vx::unwrap(first), static_cast<size_t>(vx::distance(first, last)), pred));
    }

    first = range::find_if(first, last, pred);

    if (first == last) // needed: ++src must not pass last
    {
        return last;
    }

    for (IT src = first; ++src != last;)
    {
        if (!pred(*src))
        {
            *first = vx::move(*src);
            ++first;
        }
    }

    return first;
}

// Collapses each run of consecutive equal elements to its first element.
// Returns the new logical end. Tail is unspecified, as with remove.
template <typename T>
constexpr T* unique(T* ptr, size_t num)
{
    T* const last = ptr + num;
    T* result = range::adjacent_find(ptr, num);

    if (result == last) // needed: result + 1 would pass last
    {
        return last;
    }

    for (T* it = result + 1; ++it != last;)
    {
        if (!(*result == *it))
        {
            ++result;
            *result = vx::move(*it);
        }
    }

    return result + 1;
}

// pred(a, b) returns true when a and b are equivalent
template <typename T, typename Pred>
constexpr T* unique(T* ptr, size_t num, Pred pred)
{
    T* const last = ptr + num;
    T* result = range::adjacent_find(ptr, num, pred);

    if (result == last) // needed: result + 1 would pass last
    {
        return last;
    }

    for (T* it = result + 1; ++it != last;)
    {
        if (!pred(*result, *it))
        {
            ++result;
            *result = vx::move(*it);
        }
    }

    return result + 1;
}

template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT unique(IT first, IT last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr (traits::is_contiguous_iterator<IT>::value)
    {
        return vx::rewrap(first, range::unique(vx::unwrap(first), static_cast<size_t>(vx::distance(first, last))));
    }

    IT result = range::adjacent_find(first, last);

    if (result == last) // needed: ++first below must not pass last
    {
        return last;
    }

    for (first = result, ++first; ++first != last;)
    {
        if (!(*result == *first))
        {
            ++result;
            *result = vx::move(*first);
        }
    }

    ++result;
    return result;
}

template <typename IT, typename Pred, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT unique(IT first, IT last, Pred pred)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr (traits::is_contiguous_iterator<IT>::value)
    {
        return vx::rewrap(first, range::unique(vx::unwrap(first), static_cast<size_t>(vx::distance(first, last)), pred));
    }

    IT result = range::adjacent_find(first, last, pred);

    if (result == last) // needed: ++first below must not pass last
    {
        return last;
    }

    for (first = result, ++first; ++first != last;)
    {
        if (!pred(*result, *first))
        {
            ++result;
            *result = vx::move(*first);
        }
    }

    ++result;
    return result;
}

template <typename T, typename U, typename V>
constexpr T* remove_copy(T* dst, const U* src, size_t num, const V& value)
{
    for (size_t i = 0; i < num; ++i)
    {
        if (!(src[i] == value))
        {
            *dst = src[i];
            ++dst;
        }
    }

    return dst;
}

template <typename IT1, typename IT2, typename V, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 remove_copy(IT1 dst, IT2 first, IT2 last, const V& value)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    for (; first != last; ++first)
    {
        if (!(*first == value))
        {
            *dst = *first;
            ++dst;
        }
    }

    return dst;
}

template <typename T, typename U, typename Pred>
constexpr T* remove_copy_if(T* dst, const U* src, size_t num, Pred pred)
{
    for (size_t i = 0; i < num; ++i)
    {
        if (!pred(src[i]))
        {
            *dst = src[i];
            ++dst;
        }
    }

    return dst;
}

template <typename IT1, typename IT2, typename Pred, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 remove_copy_if(IT1 dst, IT2 first, IT2 last, Pred pred)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    for (; first != last; ++first)
    {
        if (!pred(*first))
        {
            *dst = *first;
            ++dst;
        }
    }

    return dst;
}

// Copies the first element of each run of equivalent elements.
// Compares against the previous SOURCE element, so forward iterators work.
template <typename T, typename U>
constexpr T* unique_copy(T* dst, const U* src, size_t num)
{
    if (num == 0) // needed: src[0] is read
    {
        return dst;
    }

    *dst = src[0];
    ++dst;

    for (size_t i = 1; i < num; ++i)
    {
        if (!(src[i - 1] == src[i]))
        {
            *dst = src[i];
            ++dst;
        }
    }

    return dst;
}

template <typename T, typename U, typename Pred>
constexpr T* unique_copy(T* dst, const U* src, size_t num, Pred pred)
{
    if (num == 0) // needed: src[0] is read
    {
        return dst;
    }

    *dst = src[0];
    ++dst;

    for (size_t i = 1; i < num; ++i)
    {
        if (!pred(src[i - 1], src[i]))
        {
            *dst = src[i];
            ++dst;
        }
    }

    return dst;
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 unique_copy(IT1 dst, IT2 first, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if (first == last) // needed: *first is read
    {
        return dst;
    }

    IT2 prev = first;
    *dst = *first;
    ++dst;

    for (++first; first != last; ++first, ++prev)
    {
        if (!(*prev == *first))
        {
            *dst = *first;
            ++dst;
        }
    }

    return dst;
}

template <typename IT1, typename IT2, typename Pred, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 unique_copy(IT1 dst, IT2 first, IT2 last, Pred pred)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if (first == last) // needed: *first is read
    {
        return dst;
    }

    IT2 prev = first;
    *dst = *first;
    ++dst;

    for (++first; first != last; ++first, ++prev)
    {
        if (!pred(*prev, *first))
        {
            *dst = *first;
            ++dst;
        }
    }

    return dst;
}

} // namespace range
} // namespace vx
