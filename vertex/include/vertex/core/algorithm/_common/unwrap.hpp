#pragma once

#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace range {
namespace detail {

// thinking these would fit better as struct specializations

// Contiguous iterators -> raw pointer, others unchanged. Asks the trait and does not
// look for .ptr(): reverse iterators have one too, but walk the other way.
template <typename IT, VX_REQUIRES(traits::is_contiguous_iterator<IT>::value)>
constexpr auto unwrap(IT it) noexcept
{
    return mem::to_address(it);
}

template <typename IT, VX_REQUIRES(!traits::is_contiguous_iterator<IT>::value)>
constexpr IT unwrap(IT it) noexcept
{
    return it;
}

} // namespace detail
} // namespace range
} // namespace vx
