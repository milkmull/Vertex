#pragma once

namespace vx {
namespace traits {

template <typename T>
struct add_const
{
    using type = const T;
};

template <typename T>
struct add_const<T&>
{
    using type = T&;
};

//==============================================================================

template <typename T>
using add_const_t = typename add_const<T>::type;

} // namespace traits
} // namespace vx
