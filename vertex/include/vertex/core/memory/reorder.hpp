#pragma once

#include "vertex/core/bit.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace mem {

//=========================================================================
// swap / reverse_bytes / rotate
//=========================================================================
// Like mem::copy and the others: for raw bytes, with sizes in bytes. Null pointers are
// only allowed when there is nothing to do.
//
// (Not in memory.hpp, so that not everything that needs a copy includes bit.hpp.)
//=========================================================================

namespace detail {

// Swaps Chunk bytes at a time and returns how many were swapped. The size of each copy
// is a constant, so that they become plain loads and stores.
template <size_t Chunk>
inline size_t swap_chunks(unsigned char* a, unsigned char* b, const size_t bytes) noexcept
{
    size_t i = 0;

    for (; bytes - i >= Chunk; i += Chunk)
    {
        unsigned char temp_a[Chunk];
        unsigned char temp_b[Chunk];
        mem_ops::copy(temp_a, a + i, Chunk);
        mem_ops::copy(temp_b, b + i, Chunk);
        mem_ops::copy(a + i, temp_b, Chunk);
        mem_ops::copy(b + i, temp_a, Chunk);
    }

    return i;
}

} // namespace detail

// Swaps the contents of two regions that do not overlap. If they hold elements, Size can
// be the size of one: the last few bytes are then swapped in larger pieces.
template <size_t Size = 1>
inline void swap(void* a, void* b, const size_t bytes) noexcept
{
    VX_DETAIL_MEM_ON_CALL(swap);

    VX_ASSERT(bytes == 0 || (a != nullptr && b != nullptr));
    VX_ASSERT(bytes % Size == 0);

    constexpr size_t piece = (Size % 8 == 0) ? 8 : ((Size % 4 == 0) ? 4 : ((Size % 2 == 0) ? 2 : 1));

    unsigned char* const pa = static_cast<unsigned char*>(a);
    unsigned char* const pb = static_cast<unsigned char*>(b);

    // 16 bytes fit a register
    const size_t i = detail::swap_chunks<16>(pa, pb, bytes);

    // not bytes - i, so that compilers know that there are only a few left
    detail::swap_chunks<piece>(pa + i, pb + i, bytes % 16);
}

// Reverses the order of all bytes. For elements of more than one byte that also reverses
// the bytes in each of them.
inline void reverse_bytes(void* ptr, const size_t bytes) noexcept
{
    VX_DETAIL_MEM_ON_CALL(reverse_bytes);

    VX_ASSERT(bytes == 0 || ptr != nullptr);

    unsigned char* first = static_cast<unsigned char*>(ptr);
    unsigned char* last = first + bytes;

    // 8 at a time from both ends
    for (; last - first >= 16; first += 8)
    {
        last -= 8;

        uint64_t a;
        uint64_t b;
        detail::mem_ops::copy(&a, first, 8);
        detail::mem_ops::copy(&b, last, 8);
        a = bit::byteswap(a);
        b = bit::byteswap(b);
        detail::mem_ops::copy(first, &b, 8);
        detail::mem_ops::copy(last, &a, 8);
    }

    while (last - first >= 2)
    {
        --last;
        const unsigned char a = *first;
        *first = *last;
        *last = a;
        ++first;
    }
}

// Rotates so that the byte at ptr + middle becomes the first one (middle <= bytes).
// Returns where the old first byte is now: ptr + (bytes - middle).
inline void* rotate(void* ptr, const size_t bytes, const size_t middle) noexcept
{
    VX_DETAIL_MEM_ON_CALL(rotate);

    VX_ASSERT(bytes == 0 || ptr != nullptr);
    VX_ASSERT(middle <= bytes);

    constexpr size_t buffer_bytes = 512;

    unsigned char* p = static_cast<unsigned char*>(ptr);
    size_t left = middle;
    size_t right = bytes - middle;
    void* const result = p + right;

    if (left == 0 || right == 0)
    {
        return result;
    }

    // The shorter side has to fit the buffer. As long as it does not, swap it with the
    // far end of the longer side, which puts that many bytes where they belong. Two equal
    // sides only have to be swapped, whatever their size.
    while (left == right || (left > buffer_bytes && right > buffer_bytes))
    {
        const size_t shorter = left < right ? left : right;
        mem::swap(p + left - shorter, p + left, shorter);

        if (left == right)
        {
            return result;
        }

        if (left < right)
        {
            p += left;
            right -= left;
        }
        else
        {
            left -= right;
        }
    }

    unsigned char buffer[buffer_bytes];

    if (left <= right)
    {
        detail::mem_ops::copy(buffer, p, left);
        detail::mem_ops::move(p, p + left, right);
        detail::mem_ops::copy(p + right, buffer, left);
    }
    else
    {
        detail::mem_ops::copy(buffer, p + left, right);
        detail::mem_ops::move(p + right, p, left);
        detail::mem_ops::copy(p, buffer, right);
    }

    return result;
}

} // namespace mem
} // namespace vx
