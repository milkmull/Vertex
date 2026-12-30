#pragma once

#include "vertex/core/iterator.hpp"
#include "vertex/core/memory/object_lifetime.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/traits/is_trivially_default_constructible.hpp"
#include "vertex/core/traits/is_trivially_destructible.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace range {

template <typename T>
T* construct(T* ptr, size_t count)
{
    if constexpr (traits::is_trivially_default_constructible<T>::value)
    {
        // nothing to do, and no loop left behind in unoptimized builds
        return ptr + count;
    }
    else
    {
        for (const T* const last = ptr + count; ptr != last; ++ptr)
        {
            mem::construct_in_place(ptr);
        }

        return ptr;
    }
}

template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
IT construct(IT first, IT last)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    for (; first != last; ++first)
    {
        mem::construct_in_place(mem::to_address(first));
    }

    return first;
}

template <typename T>
T* destroy(T* ptr, size_t count) noexcept
{
    if constexpr (traits::is_trivially_destructible<T>::value)
    {
        return ptr + count;
    }
    else
    {
        for (const T* const last = ptr + count; ptr != last; ++ptr)
        {
            mem::destroy_in_place(ptr);
        }

        return ptr;
    }
}

template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
IT destroy(IT first, IT last) noexcept
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    using T = typename traits::value_type<IT>::type;

    if constexpr (traits::is_trivially_destructible<T>::value)
    {
        return last;
    }
    else
    {
        for (; first != last; ++first)
        {
            mem::destroy_in_place(mem::to_address(first));
        }

        return last;
    }
}

// Destroys `count` live objects starting at first. Returns first advanced by count.
template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
IT destroy_n(IT first, size_t count) noexcept
{
    using T = typename traits::value_type<IT>::type;

    if constexpr (traits::is_trivially_destructible<T>::value && traits::is_random_access_iterator<IT>::value)
    {
        return first + static_cast<traits::iter_difference_t<IT>>(count);
    }
    else
    {
        for (; 0 < count; --count)
        {
            if constexpr (!traits::is_trivially_destructible<T>::value)
            {
                mem::destroy_in_place(mem::to_address(first));
            }
            ++first;
        }

        return first;
    }
}

} // namespace range
} // namespace vx
