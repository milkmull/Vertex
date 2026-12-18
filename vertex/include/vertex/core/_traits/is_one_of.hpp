#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_same.hpp"

namespace vx {
namespace traits {

template <typename T, typename... Types>
struct is_one_of : false_type
{};

template <typename T, typename First, typename... Rest>
struct is_one_of<T, First, Rest...> : bool_constant<is_same<T, First>::value || is_one_of<T, Rest...>::value>
{};

} // namespace traits
} // namespace vx
