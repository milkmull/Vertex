#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/conditional.hpp"

namespace vx {
namespace traits {

template <typename...>
struct conjunction : true_type
{};

template <typename T>
struct conjunction<T> : T
{};

template <typename T, typename... U>
struct conjunction<T, U...> : conditional<bool(T::value), conjunction<U...>, T>::type
{};

template <typename T, typename U>
struct conjunction : conditional<bool(T::value), U, T>::type
{};

} // namespace traits
} // namespace vx
