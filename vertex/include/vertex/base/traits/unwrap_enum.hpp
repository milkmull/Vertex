#pragma once

#include "vertex/base/traits/is_enum.hpp"
#include "vertex/base/traits/underlying_type.hpp"

namespace vx {
namespace traits {

template <typename T, bool = is_enum<T>::value>
struct unwrap_enum
{
    using type = typename underlying_type<T>::type;
};

template <typename T>
struct unwrap_enum<T, false>
{
    using type = T;
};

} // namespace traits
} // namespace vx
