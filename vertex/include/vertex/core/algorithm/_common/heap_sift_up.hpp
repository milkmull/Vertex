#pragma once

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

        if (!comp(first[parent], value))
        {
            break;
        }

        first[hole] = vx::move(first[parent]);
        hole = parent;
    }

    first[hole] = vx::move(value);
}

} // namespace detail
} // namespace range
} // namespace vx
