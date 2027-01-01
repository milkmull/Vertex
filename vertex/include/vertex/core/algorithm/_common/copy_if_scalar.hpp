#pragma once

#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/traits/is_scalar.hpp"
#include "vertex/core/traits/is_volatile.hpp"

namespace vx {
namespace range {
namespace detail {

// For a value that is compared with or written to every element. Through a reference it
// has to be read again after each write, because it could be one of the elements.
template <typename T>
using copy_if_scalar = typename traits::conditional<traits::is_scalar<T>::value && !traits::is_volatile<T>::value, T, const T&>::type;

} // namespace detail
} // namespace range
} // namespace vx
