#pragma once

#include "vertex/core/_traits/is_swappable_with.hpp"

namespace vx {
namespace traits {

template <typename T, typename U>
struct is_nothrow_swappable_with : public detail::nothrow_swappable_with_impl<T, U>
{};

} // namespace traits
} // namespace vx
