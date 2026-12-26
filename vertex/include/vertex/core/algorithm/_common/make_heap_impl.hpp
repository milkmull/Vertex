#pragma once

#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/algorithm/_common/heap_sift_down.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {
namespace detail {

template <typename IT, typename Compare>
constexpr void make_heap_impl(IT first, size_t n, Compare comp)
{
    using T = typename traits::value_type<IT>::type;

    for (size_t i = n / 2; i-- > 0;)
    {
        T value = vx::move(first[static_cast<traits::iter_difference_t<IT>>(i)]);
        detail::heap_sift_down(first, i, n, value, comp);
    }
}

} // namespace detail
} // namespace range
} // namespace vx
