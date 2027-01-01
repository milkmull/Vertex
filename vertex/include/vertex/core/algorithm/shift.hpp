#pragma once

#include "vertex/core/algorithm/_common/trivial_copy.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/object_lifetime.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {

// Shifts [first, last) toward higher addresses by `count`. The destination
// slots past `last` must hold live objects (they are assigned to).
// Returns the new beginning (first + count).
template <typename T>
constexpr T* shift_forward(T* first, T* last, size_t count) noexcept
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr (traits::memmove_move_assign_is_safe<T*>::value)
        {
            mem::move(first + count, first, static_cast<size_t>(last - first) * sizeof(T));
            return first + count;
        }
    }

    for (T *src = last, *dst = last + count; src != first;)
    {
        --src;
        --dst;
        *dst = vx::move(*src);
    }

    return first + count;
}

// Same, but the slots past `last` are raw memory (constructed into).
template <typename T>
T* shift_forward_uninitialized(T* first, T* last, size_t count) noexcept
{
    if constexpr (traits::memmove_move_construct_is_safe<T*>::value && traits::memmove_move_assign_is_safe<T*>::value)
    {
        mem::move(first + count, first, static_cast<size_t>(last - first) * sizeof(T));
        return first + count;
    }
    else
    {
        for (T *src = last, *dst = last + count; src != first;)
        {
            --src;
            --dst;

            if (dst >= last)
            {
                mem::construct_in_place(dst, vx::move(*src));
            }
            else
            {
                *dst = vx::move(*src);
            }
        }

        return first + count;
    }
}

// Shifts [first, last) toward lower addresses by `count`. The slots before
// `first` must hold live objects. Returns the new end (last - count).
template <typename T>
constexpr T* shift_backward(T* first, T* last, size_t count) noexcept
{
    if (!traits::is_constant_evaluated())
    {
        if constexpr (traits::memmove_move_assign_is_safe<T*>::value)
        {
            mem::move(first - count, first, static_cast<size_t>(last - first) * sizeof(T));
            return last - count;
        }
    }

    for (T *src = first, *dst = first - count; src != last; ++src, ++dst)
    {
        *dst = vx::move(*src);
    }

    return last - count;
}

// Same, but the slots before `first` are raw memory (constructed into).
template <typename T>
T* shift_backward_uninitialized(T* first, T* last, size_t count) noexcept
{
    if constexpr (traits::memmove_move_construct_is_safe<T*>::value && traits::memmove_move_assign_is_safe<T*>::value)
    {
        mem::move(first - count, first, static_cast<size_t>(last - first) * sizeof(T));
        return last - count;
    }
    else
    {
        for (T *src = first, *dst = first - count; src != last; ++src, ++dst)
        {
            if (dst < first)
            {
                mem::construct_in_place(dst, vx::move(*src));
            }
            else
            {
                *dst = vx::move(*src);
            }
        }

        return last - count;
    }
}

} // namespace range
} // namespace vx
