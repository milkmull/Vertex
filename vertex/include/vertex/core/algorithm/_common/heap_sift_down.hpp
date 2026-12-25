#pragma once

#include "vertex/core/algorithm/_common/heap_sift_up.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {
namespace detail {

// Sifts the hole at `hole` down to a leaf, then places `value` by sifting up.
// len >= 1.
template <typename IT, typename T, typename Compare>
constexpr void heap_sift_down(IT first, size_t hole, size_t len, T& value, Compare comp)
{
    const size_t top = hole;
    size_t child = hole;

    while (child < (len - 1) / 2)
    {
        child = 2 * (child + 1);

        if (comp(first[child], first[child - 1]))
        {
            --child;
        }

        first[hole] = vx::move(first[child]);
        hole = child;
    }

    if ((len & 1) == 0 && child == (len - 2) / 2)
    {
        child = 2 * (child + 1);
        first[hole] = vx::move(first[child - 1]);
        hole = child - 1;
    }

    detail::heap_sift_up(first, hole, top, value, comp);
}

} // namespace detail
} // namespace range
} // namespace vx
