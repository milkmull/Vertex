#pragma once

#include "vertex/core/_traits/remove_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct add_pointer
{
    using type = typename remove_reference<T>::type*;
};

//==============================================================================

template <typename T>
using add_pointer_t = typename add_pointer<T>::type;

} // namespace traits
} // namespace vx
