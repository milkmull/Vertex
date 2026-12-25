#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/algorithm/_common/to_pointer.hpp"
#include "vertex/core/algorithm/copy.hpp"
#include "vertex/core/assert.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/trivial_copy.hpp"
#include "vertex/core/types.hpp"

namespace vx {

namespace range {

namespace detail {

//=========================================================================

// Swaps two NON-overlapping byte ranges in fixed-size chunks.
// Does not require T to be default constructible.
inline void swap_bytes(void* a, void* b, size_t bytes) noexcept
{
    constexpr size_t chunk_size = 64;
    unsigned char temp[chunk_size];

    unsigned char* pa = static_cast<unsigned char*>(a);
    unsigned char* pb = static_cast<unsigned char*>(b);

    while (bytes > 0)
    {
        const size_t n = bytes < chunk_size ? bytes : chunk_size;

        mem::copy(temp, pa, n);
        mem::copy(pa, pb, n);
        mem::copy(pb, temp, n);

        pa += n;
        pb += n;
        bytes -= n;
    }
}

//=========================================================================

// Rotates [p, p + left + right) bytes so the right part comes first, parking
// the shorter side in a small stack buffer. Returns false (touching nothing)
// when the shorter side doesn't fit. Kept out of rotate() because constexpr
// functions can't declare uninitialized locals before C++20.
inline bool rotate_bytes(void* p, size_t left, size_t right) noexcept
{
    constexpr size_t buffer_bytes = 512;
    unsigned char buffer[buffer_bytes];
    unsigned char* b = static_cast<unsigned char*>(p);

    if (left <= right)
    {
        if (left > buffer_bytes)
        {
            return false;
        }

        mem::copy(buffer, b, left);
        mem::move(b, b + left, right);
        mem::copy(b + right, buffer, left);
    }
    else
    {
        if (right > buffer_bytes)
        {
            return false;
        }

        mem::copy(buffer, b + left, right);
        mem::move(b + right, b, left);
        mem::copy(b, buffer, right);
    }

    return true;
}

} // namespace detail

// Swaps `count` elements between two NON-overlapping ranges; returns a + count.
template <typename T>
constexpr T* swap(T* a, T* b, size_t count) noexcept
{
    VX_ASSERT(a + count <= b || b + count <= a);

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (traits::memmove_is_safe<T*>::value)
        {
            // trivially relocatable: swap raw bytes through a small stack buffer
            detail::swap_bytes(a, b, count * sizeof(T));
            return a + count;
        }
    }

    for (size_t i = 0; i < count; ++i)
    {
        vx::swap(a[i], b[i]);
    }

    return a + count;
}

// Returns last1.
template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 swap(IT1 first1, IT1 last1, IT2 first2)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first1, last1);

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
        {
            const size_t count = static_cast<size_t>(vx::distance(first1, last1));
            range::swap(mem::to_address(first1), mem::to_address(first2), count);
            return last1;
        }
    }

    for (; first1 != last1; ++first1, ++first2)
    {
        vx::iter_swap(first1, first2);
    }

    return first1;
}

template <typename T>
constexpr void reverse(T* ptr, size_t num)
{
#if VX_STD_USE_SIMD_ALGORITHMS
    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (detail::simd_reverse_is_safe<T*>::value)
        {
            if (num >= 2)
            {
                _simd::reverse_simd<sizeof(T)>(ptr, ptr + num);
                return;
            }
        }
    }
#endif

    // num / 2 swaps; the loop is empty for num < 2
    for (size_t i = 0, half = num / 2; i < half; ++i)
    {
        vx::swap(ptr[i], ptr[num - 1 - i]);
    }
}

// Bidirectional iterators are enough. Contiguous ranges forward to the
// pointer form, so the SIMD dispatch lives in one place.
template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr void reverse(IT first, IT last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (detail::simd_reverse_is_safe<IT>::value)
        {
            range::reverse(mem::to_address(first), static_cast<size_t>(vx::distance(first, last)));
            return;
        }
    }

    // only !=, ++ and -- are required
    while (first != last)
    {
        --last;

        if (first == last)
        {
            break;
        }

        vx::iter_swap(first, last);
        ++first;
    }
}

// Rotates so that ptr[mid] becomes the first element (mid <= num).
// Returns the new position of the old first element: ptr + (num - mid).
template <typename T>
constexpr T* rotate(T* ptr, size_t num, size_t mid)
{
    VX_ASSERT(mid <= num);

    // These two exits are about work, not loop emptiness: without them the
    // fallbacks below would memmove the whole range onto itself / reverse twice.
    if (mid == 0)
    {
        return ptr + num;
    }

    if (mid == num)
    {
        return ptr;
    }

    const size_t left = mid;
    const size_t right = num - mid;

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (traits::memmove_is_safe<T*>::value)
        {
            // Park the SHORTER side in a stack buffer, memmove the longer
            // side over, then drop the buffer in: about n element moves
            // instead of the ~1.5n swaps of three reverses.
            if (detail::rotate_bytes(ptr, left * sizeof(T), right * sizeof(T)))
            {
                return ptr + right;
            }
        }
    }

    // three reverses: [0,left) [left,num) then the whole range
    range::reverse(ptr, left);
    range::reverse(ptr + left, right);
    range::reverse(ptr, num);
    return ptr + right;
}

template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr IT rotate(IT first, IT middle, IT last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, middle);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(middle, last);

    // needed: the generic paths below don't handle empty halves
    if (first == middle)
    {
        return last;
    }

    if (middle == last)
    {
        return first;
    }

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (traits::memmove_is_safe<IT>::value)
        {
            const size_t num = static_cast<size_t>(vx::distance(first, last));
            const size_t mid = static_cast<size_t>(vx::distance(first, middle));
            range::rotate(mem::to_address(first), num, mid);
            return last - mid; // first + (num - mid)
        }
    }

    if constexpr (traits::is_random_access_iterator<IT>::value)
    {
        range::reverse(first, middle);
        range::reverse(middle, last);
        range::reverse(first, last);
        return first + (last - middle);
    }
    else
    {
        // forward iterators
        IT first2 = middle;

        do
        {
            vx::iter_swap(first, first2);

            ++first;
            ++first2;

            if (first == middle)
            {
                middle = first2;
            }

        } while (first2 != last);

        const IT result = first;

        while (middle != last)
        {
            first2 = middle;

            do
            {
                vx::iter_swap(first, first2);

                ++first;
                ++first2;

                if (first == middle)
                {
                    middle = first2;
                }

            } while (first2 != last);
        }

        return result;
    }
}

// dst[i] = src[num - 1 - i] (use range::reverse for in-place). Returns dst + num.
template <typename T, typename U>
constexpr T* reverse_copy(T* dst, const U* src, size_t num)
{
    for (const U* s = src + num; s != src; ++dst)
    {
        --s;
        *dst = *s;
    }

    return dst;
}

// Source needs bidirectional iterators.
template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 reverse_copy(IT1 dst, IT2 first, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    while (first != last)
    {
        --last;
        *dst = *last;
        ++dst;
    }

    return dst;
}

// Writes the rotation of [src, src + num) to dst, so that src[mid] lands at
// dst[0]: first [mid, num), then [0, mid). mid is an index, matching
// range::rotate. Returns dst + num. (Goes through the iterator copy so T and
// U may differ, and still hits memmove when safe.)
template <typename T, typename U>
constexpr T* rotate_copy(T* dst, const U* src, size_t num, size_t mid)
{
    VX_ASSERT(mid <= num);

    T* out = range::copy(dst, src + mid, src + num);
    return range::copy(out, src, src + mid);
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 rotate_copy(IT1 dst, IT2 first, IT2 middle, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, middle);
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(middle, last);

    dst = range::copy(dst, middle, last);
    return range::copy(dst, first, middle);
}

} // namespace range

} // namespace vx
