#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_boolean : public false_type
{};

//==============================================================================

template <typename T>
struct is_boolean<const T> : public is_boolean<T>
{};

template <typename T>
struct is_boolean<volatile const T> : public is_boolean<T>
{};

template <typename T>
struct is_boolean<volatile T> : public is_boolean<T>
{};

//==============================================================================

template <>
struct is_boolean<bool> : public true_type
{};

//==============================================================================

template <typename T>
using is_bool = is_boolean<T>;

} // namespace traits
} // namespace vx
