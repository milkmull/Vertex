#pragma once

#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_void : public false_type
{};

//==============================================================================

template <>
struct is_void<void> : public true_type
{};

template <>
struct is_void<const void> : public true_type
{};

template <>
struct is_void<const volatile void> : public true_type
{};

template <>
struct is_void<volatile void> : public true_type
{};

} // namespace traits
} // namespace vx
