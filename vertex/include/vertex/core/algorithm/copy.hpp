#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/algorithm/_common/trivial_copy.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/object_lifetime.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {

template <typename T>
constexpr T* copy(T* dst, const T* src, size_t count)
{
    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (traits::memmove_is_safe<T*>::value)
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

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        using T = typename traits::value_type<IT1>::type;

        if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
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
    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
        {
            range::copy(mem::to_address(dst), mem::to_address(first), count);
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
template <typename T>
T* copy_uninitialized(T* dst, const T* src, size_t count)
{
    if constexpr (traits::memmove_is_safe<T*>::value)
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

    if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
    {
        const size_t count = static_cast<size_t>(vx::distance(first, last));
        range::copy_uninitialized(mem::to_address(dst), mem::to_address(first), count);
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
    if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
    {
        range::copy_uninitialized(mem::to_address(dst), mem::to_address(first), count);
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

template <typename T>
constexpr T* move(T* dst, T* src, size_t count)
{
    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (traits::memmove_is_safe<T*>::value)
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

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        using T = typename traits::value_type<IT1>::type;

        if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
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
    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
        {
            range::move(mem::to_address(dst), mem::to_address(first), count);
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
template <typename T>
T* move_uninitialized(T* dst, T* src, size_t count)
{
    if constexpr (traits::memmove_is_safe<T*>::value)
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

    if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
    {
        const size_t count = static_cast<size_t>(vx::distance(first, last));
        range::move_uninitialized(mem::to_address(dst), mem::to_address(first), count);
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

template <typename T>
constexpr T* copy_or_move(T* dst, T* src, size_t count)
{
    return range::move(dst, src, count);
}

template <typename IT1, typename IT2, VX_REQUIRES((traits::is_iterator<IT1>::value && traits::is_iterator<IT2>::value))>
constexpr IT1 copy_or_move(IT1 dst, IT2 first, IT2 last)
{
    return range::move(dst, first, last);
}

template <typename T>
T* copy_or_move_uninitialized(T* dst, T* src, size_t count)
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
template <typename T>
constexpr T* copy_backward(T* dst_last, const T* src, size_t count)
{
    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (traits::memmove_is_safe<T*>::value)
        {
            T* dst_first = dst_last - count;
            mem::move(dst_first, src, count * sizeof(T));
            return dst_first;
        }
    }

    for (const T* src_last = src + count; 0 < count; --count)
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

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
        {
            const size_t count = static_cast<size_t>(vx::distance(first, last));
            range::copy_backward(mem::to_address(dst_last), mem::to_address(first), count);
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

template <typename T>
constexpr T* move_backward(T* dst_last, T* src, size_t count)
{
    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr (traits::memmove_is_safe<T*>::value)
        {
            T* dst_first = dst_last - count;
            mem::move(dst_first, src, count * sizeof(T));
            return dst_first;
        }
    }

    for (T* src_last = src + count; 0 < count; --count)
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

    if (!VX_IS_CONSTANT_EVALUATED())
    {
        if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
        {
            const size_t count = static_cast<size_t>(vx::distance(first, last));
            range::move_backward(mem::to_address(dst_last), mem::to_address(first), count);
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

template <typename T>
constexpr T* copy_or_move_backward(T* dst_last, T* src, size_t count)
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
template <typename T>
T* relocate(T* dst, T* src, size_t count) noexcept
{
    if constexpr (traits::memmove_is_safe<T*>::value)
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

    if constexpr ((traits::memmove_is_safe<IT1, IT2>::value))
    {
        const size_t count = static_cast<size_t>(vx::distance(first, last));
        range::relocate(mem::to_address(dst), mem::to_address(first), count);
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
