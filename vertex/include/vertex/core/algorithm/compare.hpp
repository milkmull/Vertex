#pragma once

#include "vertex/core/algorithm/_common/memcmp_equal.hpp"
#include "vertex/core/algorithm/_common/memcmp_lexicographical.hpp"
#include "vertex/core/algorithm/minmax.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace range {
namespace detail {

//=========================================================================

// -1 / 0 / 1 ordering of two lengths
constexpr int length_order(size_t a, size_t b) noexcept
{
    return static_cast<int>(b < a) - static_cast<int>(a < b);
}

// Length of the leading part of a and b that is known to be equal, in whole
// blocks. memcmp can't report a position, so the caller compares the rest.
template <typename T, typename U>
size_t skip_equal_blocks(const T* a, const U* b, size_t count) noexcept
{
    constexpr size_t block = (sizeof(T) >= 256) ? 1 : (256 / sizeof(T));
    size_t i = 0;

    while (count - i >= block && mem::compare(a + i, b + i, block * sizeof(T)) == 0)
    {
        i += block;
    }

    return i;
}

} // namespace detail

// less and greater (vx or std) take the memcmp path when the element types allow
// it. Other comparators always run element by element.
template <typename T, typename U, typename Compare>
constexpr int compare(const T* a, size_t count_a, const U* b, size_t count_b, Compare comp)
{
    size_t n = vx::min(count_a, count_b);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_lexicographical_is_safe<const T*, const U*, Compare>::value))
        {
            const int res = mem::compare(a, b, n * sizeof(T));

            if (res == 0)
            {
                return detail::length_order(count_a, count_b);
            }

            // greater reverses the order of the values, but not of the lengths
            constexpr bool reversed = traits::detail::is_greater_pred<Compare, typename traits::remove_cv<T>::type, typename traits::remove_cv<U>::type>::value;
            return ((res < 0) != reversed) ? -1 : 1;
        }
        else if constexpr ((traits::memcmp_can_skip_equal<const T*, const U*, Compare>::value))
        {
            // Memory order is not value order here (signed or multi byte values), but
            // identical blocks can still be skipped before comparing element by element.
            const size_t skipped = detail::skip_equal_blocks(a, b, n);
            a += skipped;
            b += skipped;
            n -= skipped;
        }
    }

    for (; 0 < n; --n, ++a, ++b)
    {
        if (comp(*a, *b))
        {
            return -1;
        }

        if (comp(*b, *a))
        {
            return 1;
        }
    }

    return detail::length_order(count_a, count_b);
}

template <typename T, typename U>
constexpr int compare(const T* a, size_t count_a, const U* b, size_t count_b)
{
    return range::compare(a, count_a, b, count_b, vx::less<>{});
}

template <typename T, typename U>
constexpr int compare(const T* a, const U* b, size_t count)
{
    return range::compare(a, count, b, count);
}

template <typename T, typename U, typename Compare>
constexpr int compare(const T* a, const U* b, size_t count, Compare comp)
{
    return range::compare(a, count, b, count, comp);
}

template <typename IT1, typename IT2, typename Compare, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr int compare(IT1 first1, IT1 last1, IT2 first2, IT2 last2, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_lexicographical_is_safe<IT1, IT2, Compare>::value || traits::memcmp_can_skip_equal<IT1, IT2, Compare>::value))
        {
            return range::compare(
                mem::to_address(first1), static_cast<size_t>(vx::distance(first1, last1)),
                mem::to_address(first2), static_cast<size_t>(vx::distance(first2, last2)), comp);
        }
    }

    for (; first1 != last1 && first2 != last2; ++first1, ++first2)
    {
        if (comp(*first1, *first2))
        {
            return -1;
        }

        if (comp(*first2, *first1))
        {
            return 1;
        }
    }

    // whichever range still has elements is the greater one
    return static_cast<int>(first1 != last1) - static_cast<int>(first2 != last2);
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr int compare(IT1 first1, IT1 last1, IT2 first2, IT2 last2)
{
    return range::compare(first1, last1, first2, last2, vx::less<>{});
}

template <typename IT1, typename IT2, typename Compare, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr bool lexicographical_compare(IT1 first1, IT1 last1, IT2 first2, IT2 last2, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

    if constexpr ((traits::memcmp_lexicographical_is_safe<IT1, IT2, Compare>::value || traits::memcmp_can_skip_equal<IT1, IT2, Compare>::value))
    {
        return range::compare(first1, last1, first2, last2, comp) < 0;
    }

    for (; first1 != last1; ++first1, ++first2)
    {
        if (first2 == last2)
        {
            return false;
        }

        if (comp(*first1, *first2))
        {
            return true;
        }

        if (comp(*first2, *first1))
        {
            return false;
        }
    }

    return first2 != last2;
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr bool lexicographical_compare(IT1 first1, IT1 last1, IT2 first2, IT2 last2)
{
    return range::lexicographical_compare(first1, last1, first2, last2, vx::less<>{});
}

// Both ranges have `count` elements.
template <typename T, typename U>
constexpr bool equal(const T* a, const U* b, size_t count)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_equal_is_safe<const T*, const U*>::value))
        {
            return static_cast<const void*>(a) == static_cast<const void*>(b) || mem::compare(a, b, count * sizeof(T)) == 0;
        }
    }

    for (; 0 < count; --count, ++a, ++b)
    {
        if (!(*a == *b))
        {
            return false;
        }
    }

    return true;
}

template <typename T, typename U, typename Pred>
constexpr bool equal(const T* a, const U* b, size_t count, Pred pred)
{
    if (!traits::is_constant_evaluated())
    {
        // equal_to, where comparing as its type is the same as comparing bits
        if constexpr ((traits::memcmp_equal_is_safe<const T*, const U*, Pred>::value))
        {
            return static_cast<const void*>(a) == static_cast<const void*>(b) || mem::compare(a, b, count * sizeof(T)) == 0;
        }
    }

    for (; 0 < count; --count, ++a, ++b)
    {
        if (!pred(*a, *b))
        {
            return false;
        }
    }

    return true;
}

// Ranges of different size are never equal.
template <typename T, typename U>
constexpr bool equal(const T* a, size_t count_a, const U* b, size_t count_b)
{
    return count_a == count_b && range::equal(a, b, count_a);
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr bool equal(IT1 first1, IT1 last1, IT2 first2)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_equal_is_safe<IT1, IT2>::value))
        {
            return range::equal(
                mem::to_address(first1), mem::to_address(first2),
                static_cast<size_t>(vx::distance(first1, last1)));
        }
    }

    for (; first1 != last1; ++first1, ++first2)
    {
        if (!(*first1 == *first2))
        {
            return false;
        }
    }

    return true;
}

template <typename IT1, typename IT2, typename Pred, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value && !traits::is_iterator<Pred>::value))>
constexpr bool equal(IT1 first1, IT1 last1, IT2 first2, Pred pred)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_equal_is_safe<IT1, IT2, Pred>::value))
        {
            return range::equal(
                mem::to_address(first1), mem::to_address(first2),
                static_cast<size_t>(vx::distance(first1, last1)), pred);
        }
    }

    for (; first1 != last1; ++first1, ++first2)
    {
        if (!pred(*first1, *first2))
        {
            return false;
        }
    }

    return true;
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr bool equal(IT1 first1, IT1 last1, IT2 first2, IT2 last2)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

    if constexpr ((traits::is_random_access_iterator<IT1>::value && traits::is_random_access_iterator<IT2>::value))
    {
        // O(1) length check, then the 3-iterator form gets the memcmp path
        return vx::distance(first1, last1) == vx::distance(first2, last2) && range::equal(first1, last1, first2);
    }
    else
    {
        for (; first1 != last1 && first2 != last2; ++first1, ++first2)
        {
            if (!(*first1 == *first2))
            {
                return false;
            }
        }

        return first1 == last1 && first2 == last2;
    }
}

template <typename IT1, typename IT2>
struct mismatch_result
{
    IT1 first;
    IT2 second;
};

// Returns the first position where the ranges differ. If they are equal,
// returns {a + count, b + count}.
template <typename T, typename U>
constexpr mismatch_result<const T*, const U*> mismatch(const T* a, const U* b, size_t count)
{
    size_t i = 0;

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_equal_is_safe<const T*, const U*>::value))
        {
            // the loop below pinpoints the element inside the first block that differs
            i = detail::skip_equal_blocks(a, b, count);
        }
    }

    for (; i < count; ++i)
    {
        if (!(a[i] == b[i]))
        {
            break;
        }
    }

    return { a + i, b + i };
}

template <typename T, typename U, typename Pred>
constexpr mismatch_result<const T*, const U*> mismatch(const T* a, const U* b, size_t count, Pred pred)
{
    size_t i = 0;

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_equal_is_safe<const T*, const U*, Pred>::value))
        {
            i = detail::skip_equal_blocks(a, b, count);
        }
    }

    for (; i < count; ++i)
    {
        if (!pred(a[i], b[i]))
        {
            break;
        }
    }

    return { a + i, b + i };
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr mismatch_result<IT1, IT2> mismatch(IT1 first1, IT1 last1, IT2 first2)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_equal_is_safe<IT1, IT2>::value))
        {
            const auto* p = mem::to_address(first1);
            const auto* q = mem::to_address(first2);

            const auto r = range::mismatch(p, q, static_cast<size_t>(vx::distance(first1, last1)));
            return { first1 + (r.first - p), first2 + (r.second - q) };
        }
    }

    for (; first1 != last1; ++first1, ++first2)
    {
        if (!(*first1 == *first2))
        {
            break;
        }
    }

    return { first1, first2 };
}

template <typename IT1, typename IT2, typename Pred, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value && !traits::is_iterator<Pred>::value))>
constexpr mismatch_result<IT1, IT2> mismatch(IT1 first1, IT1 last1, IT2 first2, Pred pred)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memcmp_equal_is_safe<IT1, IT2, Pred>::value))
        {
            const auto* p = mem::to_address(first1);
            const auto* q = mem::to_address(first2);

            const auto r = range::mismatch(p, q, static_cast<size_t>(vx::distance(first1, last1)), pred);
            return { first1 + (r.first - p), first2 + (r.second - q) };
        }
    }

    for (; first1 != last1; ++first1, ++first2)
    {
        if (!pred(*first1, *first2))
        {
            break;
        }
    }

    return { first1, first2 };
}

// Stops at the end of the shorter range.
template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr mismatch_result<IT1, IT2> mismatch(IT1 first1, IT1 last1, IT2 first2, IT2 last2)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

    if constexpr ((traits::is_random_access_iterator<IT1>::value && traits::is_random_access_iterator<IT2>::value))
    {
        // clamp to the shorter length, then use the memcmp-capable 3-iterator form
        const auto n1 = vx::distance(first1, last1);
        const auto n2 = vx::distance(first2, last2);
        return range::mismatch(first1, n1 < n2 ? last1 : first1 + n2, first2);
    }
    else
    {
        for (; first1 != last1 && first2 != last2; ++first1, ++first2)
        {
            if (!(*first1 == *first2))
            {
                break;
            }
        }

        return { first1, first2 };
    }
}

} // namespace range
} // namespace vx
