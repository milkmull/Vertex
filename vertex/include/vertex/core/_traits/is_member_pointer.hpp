#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_member_function_pointer.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_member_pointer : public bool_constant<is_member_function_pointer<T>::value>
{};

template <typename T, typename U>
struct is_member_pointer<U T::*> : public true_type
{};

//=========================================================================

template <typename T, typename U>
struct is_member_pointer<U T::* const> : public true_type
{};

template <typename T, typename U>
struct is_member_pointer<U T::* const volatile> : public true_type
{};

template <typename T, typename U>
struct is_member_pointer<U T::* volatile> : public true_type
{};

} // namespace traits
} // namespace vx
