#pragma once

#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/algorithm/_common/heap_pop_to.hpp"
#include "vertex/base/types.hpp"

namespace vx {
namespace range {
namespace detail {

template <typename IT, typename Compare>
constexpr void sort_heap_impl(IT first, size_t n, Compare comp)
{
    for (; n > 1; --n)
    {
        detail::heap_pop_to(first, n - 1, first + static_cast<traits::iter_difference_t<IT>>(n - 1), comp);
    }
}

} // namespace detail
} // namespace range
} // namespace vx
