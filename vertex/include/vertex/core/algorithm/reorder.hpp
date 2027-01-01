#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/algorithm/_common/trivial_copy.hpp"
#include "vertex/core/algorithm/copy.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {
namespace detail {

//=========================================================================

// Swaps two NON-overlapping byte ranges. Does not require T to be default
// constructible. The sizes are constants, so the copies become plain loads and stores.
template <size_t Chunk>
inline size_t swap_chunks(unsigned char* a, unsigned char* b, size_t bytes) noexcept
{
    size_t i = 0;

    for (; bytes - i >= Chunk; i += Chunk)
    {
        unsigned char temp_a[Chunk];
        unsigned char temp_b[Chunk];
        mem::copy(temp_a, a + i, Chunk);
        mem::copy(temp_b, b + i, Chunk);
        mem::copy(a + i, temp_b, Chunk);
        mem::copy(b + i, temp_a, Chunk);
    }

    return i;
}

// 16 bytes at a time, which fit a register, and then the rest in pieces of Unit bytes.
// Unit must divide `bytes`.
template <size_t Unit = 1>
inline void swap_bytes(void* a, void* b, size_t bytes) noexcept
{
    unsigned char* pa = static_cast<unsigned char*>(a);
    unsigned char* pb = static_cast<unsigned char*>(b);

    const size_t i = detail::swap_chunks<16>(pa, pb, bytes);

    // not bytes - i, so that compilers know that there are only a few left
    detail::swap_chunks<Unit>(pa + i, pb + i, bytes % 16);
}

// The largest Unit for elements of Size bytes: 1, 2, 4 or 8
template <size_t Size>
constexpr size_t swap_unit = (Size % 8 == 0) ? 8 : (Size % 4 == 0) ? 4
    : (Size % 2 == 0)                                              ? 2
                                                                   : 1;

//=========================================================================

// Rotates [p, p + left + right) bytes so the right part comes first. Parks the
// shorter side in a small stack buffer and moves the longer one over. As long as it
// does not fit, swaps the shorter side with the far end of the longer one, which puts
// that many bytes where they belong.
inline void rotate_bytes(void* p, size_t left, size_t right) noexcept
{
    constexpr size_t buffer_bytes = 512;
    unsigned char buffer[buffer_bytes];
    unsigned char* b = static_cast<unsigned char*>(p);

    while (left > buffer_bytes && right > buffer_bytes)
    {
        const bool left_is_shorter = left <= right;
        const size_t shorter = left_is_shorter ? left : right;

        // one call, because it can be inlined
        detail::swap_bytes(b + left - shorter, b + left, shorter);

        if (left_is_shorter)
        {
            b += left;
            right -= left;
        }
        else
        {
            left -= right;
        }
    }

    if (left <= right)
    {
        mem::copy(buffer, b, left);
        mem::move(b, b + left, right);
        mem::copy(b + right, buffer, left);
    }
    else
    {
        mem::copy(buffer, b + left, right);
        mem::move(b + right, b, left);
        mem::copy(b, buffer, right);
    }
}

// Reverses bytes, 8 at a time from both ends
inline void reverse_bytes(unsigned char* ptr, size_t num) noexcept
{
    unsigned char* last = ptr + num;

    for (; last - ptr >= 16; ptr += 8)
    {
        last -= 8;

        uint64_t a;
        uint64_t b;
        mem::copy(&a, ptr, 8);
        mem::copy(&b, last, 8);
        a = bit::byteswap(a);
        b = bit::byteswap(b);
        mem::copy(ptr, &b, 8);
        mem::copy(last, &a, 8);
    }

    while (last - ptr >= 2)
    {
        --last;
        const unsigned char a = *ptr;
        *ptr = *last;
        *last = a;
        ++ptr;
    }
}

} // namespace detail

// Swaps `count` elements between two NON-overlapping ranges; returns a + count.
template <typename T>
constexpr T* swap(T* a, T* b, size_t count) noexcept
{
    VX_ASSERT(a + count <= b || b + count <= a);

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (traits::memmove_swap_is_safe<T*>::value)
        {
            // trivial to swap: exchange raw bytes through a small stack buffer
            detail::swap_bytes<detail::swap_unit<sizeof(T)>>(a, b, count * sizeof(T));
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
        if constexpr ((traits::memmove_swap_is_safe<IT1, IT2>::value))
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
    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (sizeof(T) == 1 && traits::memmove_swap_is_safe<T*>::value)
        {
            detail::reverse_bytes(reinterpret_cast<unsigned char*>(ptr), num);
            return;
        }
    }

    // num / 2 swaps; the loop is empty for num < 2
    for (size_t i = 0, half = num / 2; i < half; ++i)
    {
        vx::swap(ptr[i], ptr[num - 1 - i]);
    }
}

// Bidirectional iterators are enough.
template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
constexpr void reverse(IT first, IT last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr (traits::is_contiguous_iterator<IT>::value)
    {
        range::reverse(mem::to_address(first), static_cast<size_t>(vx::distance(first, last)));
        return;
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
        if constexpr (traits::memmove_swap_is_safe<T*>::value)
        {
            detail::rotate_bytes(ptr, left * sizeof(T), right * sizeof(T));
            return ptr + right;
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
        if constexpr (traits::memmove_swap_is_safe<IT>::value)
        {
            const size_t num = static_cast<size_t>(vx::distance(first, last));
            const size_t mid = static_cast<size_t>(vx::distance(first, middle));
            range::rotate(mem::to_address(first), num, mid);
            return last - static_cast<traits::iter_difference_t<IT>>(mid); // first + (num - mid)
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

    const auto begin = vx::unwrap(first);
    auto it = vx::unwrap(last);
    auto out = vx::unwrap(dst);

    while (begin != it)
    {
        --it;
        *out = *it;
        ++out;
    }

    return vx::rewrap(dst, out);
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
