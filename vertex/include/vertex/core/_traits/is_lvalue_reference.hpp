#pragma once

#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_lvalue_reference : public false_type
{};

//=========================================================================

template <typename T>
struct is_lvalue_reference<T&> : public true_type
{};

//=========================================================================

template <typename T>
struct is_lvalue_reference<T& const> : public true_type
{};

template <typename T>
struct is_lvalue_reference<T& volatile> : public true_type
{};

template <typename T>
struct is_lvalue_reference<T& const volatile> : public true_type
{};

} // namespace traits
} // namespace vx
