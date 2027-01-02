#pragma once

#include "vertex/core/algorithm/_common/trivial_copy.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/memory/object_lifetime.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/base/traits/is_constant_evaluated.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/base/traits/value_type.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"

namespace vx {
namespace range {

// The iterator overloads call mem:: directly instead of forwarding to the pointer
// overloads: a move_iterator turns copy into a move, and a raw pointer can't say so.

template <typename T, typename U>
constexpr T* copy(T* dst, const U* src, size_t count)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memmove_copy_assign_is_safe<const U*, T*>::value))
        {
            mem::move(dst, src, count * sizeof(T));
            return dst + count;
        }
    }

    for (; 0 < count; --count, ++src, ++dst)
    {
        *dst = *src;
    }

    return dst;
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 copy(IT1 dst, IT2 first, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if (!traits::is_constant_evaluated())
    {
        using T = typename traits::value_type<IT1>::type;

        if constexpr ((traits::memmove_copy_assign_is_safe<IT2, IT1>::value))
        {
            const size_t count = static_cast<size_t>(vx::distance(first, last));
            mem::move(mem::to_address(dst), mem::to_address(first), count * sizeof(T));
            return dst + static_cast<traits::iter_difference_t<IT1>>(count);
        }
    }

    for (; first != last; ++first, ++dst)
    {
        *dst = *first;
    }

    return dst;
}

// Assigns `count` elements from first to dst. Returns dst advanced by count.
template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 copy_n(IT1 dst, IT2 first, size_t count)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memmove_copy_assign_is_safe<IT2, IT1>::value))
        {
            mem::move(mem::to_address(dst), mem::to_address(first), count * sizeof(*mem::to_address(dst)));
            return dst + static_cast<traits::iter_difference_t<IT1>>(count);
        }
    }

    for (; 0 < count; --count, ++dst, ++first)
    {
        *dst = *first;
    }

    return dst;
}

// dst is uninitialized memory and must not overlap src
template <typename T, typename U>
T* copy_uninitialized(T* dst, const U* src, size_t count)
{
    if constexpr ((traits::memmove_copy_construct_is_safe<const U*, T*>::value))
    {
        mem::copy(dst, src, count * sizeof(T));
        return dst + count;
    }
    else
    {
        for (; 0 < count; --count, ++src, ++dst)
        {
            mem::construct_in_place(dst, *src);
        }

        return dst;
    }
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
IT1 copy_uninitialized(IT1 dst, IT2 first, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr ((traits::memmove_copy_construct_is_safe<IT2, IT1>::value))
    {
        const size_t count = static_cast<size_t>(vx::distance(first, last));
        mem::copy(mem::to_address(dst), mem::to_address(first), count * sizeof(*mem::to_address(dst)));
        return dst + static_cast<traits::iter_difference_t<IT1>>(count);
    }
    else
    {
        for (; first != last; ++first, ++dst)
        {
            mem::construct_in_place(mem::to_address(dst), *first);
        }

        return dst;
    }
}

// dst is raw memory and must not overlap the source. No rollback if a
// constructor throws.
template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
IT1 copy_uninitialized_n(IT1 dst, IT2 first, size_t count)
{
    if constexpr ((traits::memmove_copy_construct_is_safe<IT2, IT1>::value))
    {
        mem::copy(mem::to_address(dst), mem::to_address(first), count * sizeof(*mem::to_address(dst)));
        return dst + static_cast<traits::iter_difference_t<IT1>>(count);
    }
    else
    {
        for (; 0 < count; --count, ++dst, ++first)
        {
            mem::construct_in_place(mem::to_address(dst), *first);
        }

        return dst;
    }
}

template <typename T, typename U>
constexpr T* move(T* dst, U* src, size_t count)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memmove_move_assign_is_safe<U*, T*>::value))
        {
            mem::move(dst, src, count * sizeof(T));
            return dst + count;
        }
    }

    for (; 0 < count; --count, ++src, ++dst)
    {
        *dst = vx::move(*src);
    }

    return dst;
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 move(IT1 dst, IT2 first, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if (!traits::is_constant_evaluated())
    {
        using T = typename traits::value_type<IT1>::type;

        if constexpr ((traits::memmove_move_assign_is_safe<IT2, IT1>::value))
        {
            const size_t count = static_cast<size_t>(vx::distance(first, last));
            mem::move(mem::to_address(dst), mem::to_address(first), count * sizeof(T));
            return dst + static_cast<traits::iter_difference_t<IT1>>(count);
        }
    }

    for (; first != last; ++first, ++dst)
    {
        *dst = vx::move(*first);
    }

    return dst;
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 move_n(IT1 dst, IT2 first, size_t count)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memmove_move_assign_is_safe<IT2, IT1>::value))
        {
            mem::move(mem::to_address(dst), mem::to_address(first), count * sizeof(*mem::to_address(dst)));
            return dst + static_cast<traits::iter_difference_t<IT1>>(count);
        }
    }

    for (; 0 < count; --count, ++dst, ++first)
    {
        *dst = vx::move(*first);
    }

    return dst;
}

// dst is uninitialized memory
template <typename T, typename U>
T* move_uninitialized(T* dst, U* src, size_t count)
{
    if constexpr ((traits::memmove_move_construct_is_safe<U*, T*>::value))
    {
        mem::move(dst, src, count * sizeof(T));
        return dst + count;
    }
    else
    {
        for (; 0 < count; --count, ++src, ++dst)
        {
            mem::construct_in_place(dst, vx::move(*src));
        }

        return dst;
    }
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
IT1 move_uninitialized(IT1 dst, IT2 first, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr ((traits::memmove_move_construct_is_safe<IT2, IT1>::value))
    {
        const size_t count = static_cast<size_t>(vx::distance(first, last));
        mem::move(mem::to_address(dst), mem::to_address(first), count * sizeof(*mem::to_address(dst)));
        return dst + static_cast<traits::iter_difference_t<IT1>>(count);
    }
    else
    {
        for (; first != last; ++first, ++dst)
        {
            mem::construct_in_place(mem::to_address(dst), vx::move(*first));
        }

        return dst;
    }
}

template <typename T, typename U>
constexpr T* copy_or_move(T* dst, U* src, size_t count)
{
    return range::move(dst, src, count);
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 copy_or_move(IT1 dst, IT2 first, IT2 last)
{
    return range::move(dst, first, last);
}

template <typename T, typename U>
T* copy_or_move_uninitialized(T* dst, U* src, size_t count)
{
    return range::move_uninitialized(dst, src, count);
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
IT1 copy_or_move_uninitialized(IT1 dst, IT2 first, IT2 last)
{
    return range::move_uninitialized(dst, first, last);
}

// dst_last is one past the destination; src is the BEGINNING of the source.
// Returns the beginning of the written destination.
template <typename T, typename U>
constexpr T* copy_backward(T* dst_last, const U* src, size_t count)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memmove_copy_assign_is_safe<const U*, T*>::value))
        {
            T* dst_first = dst_last - count;
            mem::move(dst_first, src, count * sizeof(T));
            return dst_first;
        }
    }

    for (const U* src_last = src + count; 0 < count; --count)
    {
        --src_last;
        --dst_last;
        *dst_last = *src_last;
    }

    return dst_last;
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 copy_backward(IT1 dst_last, IT2 first, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memmove_copy_assign_is_safe<IT2, IT1>::value))
        {
            const size_t count = static_cast<size_t>(vx::distance(first, last));
            mem::move(mem::to_address(dst_last) - count, mem::to_address(first), count * sizeof(*mem::to_address(dst_last)));
            return dst_last - static_cast<traits::iter_difference_t<IT1>>(count);
        }
    }

    while (first != last)
    {
        --last;
        --dst_last;
        *dst_last = *last;
    }

    return dst_last;
}

template <typename T, typename U>
constexpr T* move_backward(T* dst_last, U* src, size_t count)
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memmove_move_assign_is_safe<U*, T*>::value))
        {
            T* dst_first = dst_last - count;
            mem::move(dst_first, src, count * sizeof(T));
            return dst_first;
        }
    }

    for (U* src_last = src + count; 0 < count; --count)
    {
        --src_last;
        --dst_last;
        *dst_last = vx::move(*src_last);
    }

    return dst_last;
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 move_backward(IT1 dst_last, IT2 first, IT2 last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if (!traits::is_constant_evaluated())
    {
        if constexpr ((traits::memmove_move_assign_is_safe<IT2, IT1>::value))
        {
            const size_t count = static_cast<size_t>(vx::distance(first, last));
            mem::move(mem::to_address(dst_last) - count, mem::to_address(first), count * sizeof(*mem::to_address(dst_last)));
            return dst_last - static_cast<traits::iter_difference_t<IT1>>(count);
        }
    }

    while (first != last)
    {
        --last;
        --dst_last;
        *dst_last = vx::move(*last);
    }

    return dst_last;
}

template <typename T, typename U>
constexpr T* copy_or_move_backward(T* dst_last, U* src, size_t count)
{
    return range::move_backward(dst_last, src, count);
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 copy_or_move_backward(IT1 dst_last, IT2 first, IT2 last)
{
    return range::move_backward(dst_last, first, last);
}

// Move-constructs each element into raw dst, then destroys the source.
// dst must not overlap src, or must precede it.
template <typename T, typename U>
T* relocate(T* dst, U* src, size_t count) noexcept
{
    if constexpr ((traits::memmove_relocate_is_safe<U*, T*>::value))
    {
        mem::move(dst, src, count * sizeof(T));
        return dst + count;
    }
    else
    {
        for (; 0 < count; --count, ++src, ++dst)
        {
            mem::construct_in_place(dst, vx::move(*src));
            mem::destroy_in_place(src);
        }

        return dst;
    }
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
IT1 relocate(IT1 dst, IT2 first, IT2 last) noexcept
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    if constexpr ((traits::memmove_relocate_is_safe<IT2, IT1>::value))
    {
        const size_t count = static_cast<size_t>(vx::distance(first, last));
        mem::move(mem::to_address(dst), mem::to_address(first), count * sizeof(*mem::to_address(dst)));
        return dst + static_cast<traits::iter_difference_t<IT1>>(count);
    }
    else
    {
        for (; first != last; ++first, ++dst)
        {
            mem::construct_in_place(mem::to_address(dst), vx::move(*first));
            mem::destroy_in_place(mem::to_address(first));
        }

        return dst;
    }
}

template <typename T, typename U, typename Pred>
constexpr T* copy_if(T* dst, const U* src, size_t num, Pred pred)
{
    for (size_t i = 0; i < num; ++i)
    {
        if (pred(src[i]))
        {
            *dst = src[i];
            ++dst;
        }
    }

    return dst;
}

template <typename IT1, typename IT2, typename Pred, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 copy_if(IT1 dst, IT2 first, IT2 last, Pred pred)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    for (; first != last; ++first)
    {
        if (pred(*first))
        {
            *dst = *first;
            ++dst;
        }
    }

    return dst;
}

} // namespace range
} // namespace vx
