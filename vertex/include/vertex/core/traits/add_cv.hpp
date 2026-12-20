#pragma once

namespace vx {
namespace traits {

template <typename T>
struct add_cv
{
    using type = const volatile T;
};

template <typename T>
struct add_cv<T&>
{
    using type = T&;
};

//==============================================================================

template <typename T>
using add_cv_t = typename add_cv<T>::type;

} // namespace traits
} // namespace vx
