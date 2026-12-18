#pragma once

#include "vertex/core/_traits/add_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct add_lvalue_reference
{
    using type = typename add_reference<T>::type;
};

template <typename T>
struct add_lvalue_reference<T&&>
{
    using type = T&;
};

//==============================================================================

template <typename T>
using add_lvalue_reference_t = typename add_lvalue_reference<T>::type;

} // namespace traits
} // namespace vx
