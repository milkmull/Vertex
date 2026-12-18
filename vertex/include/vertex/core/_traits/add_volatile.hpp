#pragma once

namespace vx {
namespace traits {

template <typename T>
struct add_volatile
{
    using type = volatile T;
};

template <typename T>
struct add_volatile<T&>
{
    using type = T&;
};

//==============================================================================

template <typename T>
using add_volatile_t = typename add_volatile<T>::type;

} // namespace traits
} // namespace vx
