#pragma once

#include "vertex/core/algorithm/_common/heap_sift_down.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {
namespace detail {

// Moves the heap top into *result and re-inserts the old *result into the
// remaining heap [first, first + len).
template <typename IT, typename Compare>
constexpr void heap_pop_to(IT first, size_t len, IT result, Compare comp)
{
    using T = typename traits::value_type<IT>::type;

    T value = vx::move(*result);
    *result = vx::move(*first);
    detail::heap_sift_down(first, 0, len, value, comp);
}

} // namespace detail
} // namespace range
} // namespace vx
