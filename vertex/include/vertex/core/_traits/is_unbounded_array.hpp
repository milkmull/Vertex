#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_unbounded_array : false_type
{};

template <typename T>
struct is_unbounded_array<T[]> : true_type
{};

//==============================================================================

template <typename T>
struct is_unbounded_array<const T[]> : true_type
{};

template <typename T>
struct is_unbounded_array<volatile T[]> : true_type
{};

template <typename T>
struct is_unbounded_array<const volatile T[]> : true_type
{};

} // namespace traits
} // namespace vx
