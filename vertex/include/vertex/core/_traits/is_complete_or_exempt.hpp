#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_array.hpp"
#include "vertex/core/_traits/is_complete.hpp"
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/_traits/is_reference.hpp"
#include "vertex/core/_traits/is_unbounded_array.hpp"
#include "vertex/core/_traits/is_void.hpp"

namespace vx {
namespace traits {

// The standard's precondition for most type relationship traits: the type must
// be complete, cv void, or an array of unknown bound. References and function
// types are also accepted because is_complete may report them as incomplete
// even though they are valid arguments.
template <typename T>
struct is_complete_or_exempt : bool_constant<is_complete<T>::value || is_void<T>::value || is_unbounded_array<T>::value || is_reference<T>::value || is_function<T>::value>
{};

template <typename... Ts>
struct is_complete_or_exempt_all : true_type
{};

template <typename T, typename... Ts>
struct is_complete_or_exempt_all<T, Ts...> : bool_constant<is_complete_or_exempt<T>::value && is_complete_or_exempt_all<Ts...>::value>
{};

} // namespace traits
} // namespace vx
