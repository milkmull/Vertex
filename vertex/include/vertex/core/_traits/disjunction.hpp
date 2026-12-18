#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/conditional.hpp"

namespace vx {
namespace traits {

template <typename...>
struct disjunction : false_type
{};

template <typename T>
struct disjunction<T> : T
{};

template <typename T, typename... U>
struct disjunction<T, U...> : conditional<bool(T::value), T, disjunction<U...>>::type
{};

template <typename T, typename U>
struct disjunction : conditional<bool(T::value), T, U>::type
{};

} // namespace traits
} // namespace vx
