#pragma once

#include "vertex/core/_traits/is_array.hpp"
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/_traits/remove_cv.hpp"
#include "vertex/core/_traits/remove_extent.hpp"
#include "vertex/core/_traits/remove_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct type_identity
{
    using type = T;
};

//==============================================================================

template <typename T>
using type_identity_t = typename type_identity<T>::type;

} // namespace traits
} // namespace vx
