#pragma once

#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <typename T>
struct remove_const
{
    using type = T;
};

template <typename T>
struct remove_const<const T>
{
    using type = T;
};

//==============================================================================

template <typename T, size_t N>
struct remove_const<const T[N]>
{
    using type = T[N];
};

template <typename T>
struct remove_const<const T[]>
{
    using type = T[];
};

//==============================================================================

template <typename T>
using remove_const_t = typename remove_const<T>::type;

} // namespace traits
} // namespace vx
