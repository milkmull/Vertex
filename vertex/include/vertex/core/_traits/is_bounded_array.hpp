#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_bounded_array : false_type
{};

template <typename T, size_t N>
struct is_bounded_array<T[N]> : true_type
{};

//==============================================================================

template <typename T, size_t N>
struct is_bounded_array<const T[N]> : true_type
{};

template <typename T, size_t N>
struct is_bounded_array<volatile T[N]> : true_type
{};

template <typename T, size_t N>
struct is_bounded_array<const volatile T[N]> : true_type
{};

} // namespace traits
} // namespace vx
