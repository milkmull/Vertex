#pragma once

#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {
namespace detail {

// Moves `value` up from `hole` while its parent is smaller (never above `top`).
template <typename IT, typename T, typename Compare>
constexpr void heap_sift_up(IT first, size_t hole, size_t top, T& value, Compare comp)
{
    while (hole > top)
    {
        const size_t parent = (hole - 1) / 2;

        if (!comp(first[static_cast<traits::iter_difference_t<IT>>(parent)], value))
        {
            break;
        }

        first[static_cast<traits::iter_difference_t<IT>>(hole)] = vx::move(first[static_cast<traits::iter_difference_t<IT>>(parent)]);
        hole = parent;
    }

    first[static_cast<traits::iter_difference_t<IT>>(hole)] = vx::move(value);
}

} // namespace detail
} // namespace range
} // namespace vx
