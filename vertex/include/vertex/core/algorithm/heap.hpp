#pragma once

#include "vertex/core/algorithm/_common/heap_pop_to.hpp"
#include "vertex/core/algorithm/_common/heap_sift_up.hpp"
#include "vertex/core/algorithm/_common/make_heap_impl.hpp"
#include "vertex/core/algorithm/_common/sort_heap_impl.hpp"
#include "vertex/core/algorithm/_common/unwrap.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace range {

template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void make_heap(IT first, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
    detail::make_heap_impl(detail::unwrap(first), static_cast<size_t>(last - first), comp);
}

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void make_heap(IT first, IT last)
{
    range::make_heap(first, last, vx::less<>{});
}

// The new element is at last - 1.
template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void push_heap(IT first, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    using T = typename traits::value_type<IT>::type;

    const auto f = detail::unwrap(first);
    const size_t n = static_cast<size_t>(last - first);

    T value = vx::move(f[static_cast<traits::iter_difference_t<IT>>(n - 1)]);
    detail::heap_sift_up(f, n - 1, 0, value, comp);
}

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void push_heap(IT first, IT last)
{
    range::push_heap(first, last, vx::less<>{});
}

// Moves the top to last - 1 and restores the heap in [first, last - 1).
template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void pop_heap(IT first, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    const auto f = detail::unwrap(first);
    const size_t n = static_cast<size_t>(last - first);

    if (n >= 2) // needed: n == 1 would self-move
    {
        detail::heap_pop_to(f, n - 1, f + static_cast<traits::iter_difference_t<IT>>(n - 1), comp);
    }
}

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void pop_heap(IT first, IT last)
{
    range::pop_heap(first, last, vx::less<>{});
}

template <typename IT, typename Compare, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void sort_heap(IT first, IT last, Compare comp)
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
    detail::sort_heap_impl(detail::unwrap(first), static_cast<size_t>(last - first), comp);
}

template <typename IT, VX_REQUIRES(traits::is_random_access_iterator<IT>::value)>
constexpr void sort_heap(IT first, IT last)
{
    range::sort_heap(first, last, vx::less<>{});
}

} // namespace range
} // namespace vx
