#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_array : public false_type
{};

//==============================================================================

template <typename T, std::size_t N>
struct is_array<T[N]> : public true_type
{};

template <typename T, std::size_t N>
struct is_array<const T[N]> : public true_type
{};

template <typename T, std::size_t N>
struct is_array<volatile T[N]> : public true_type
{};

template <typename T, std::size_t N>
struct is_array<const volatile T[N]> : public true_type
{};

//==============================================================================

template <typename T>
struct is_array<T[]> : public true_type
{};

template <typename T>
struct is_array<const T[]> : public true_type
{};

template <typename T>
struct is_array<const volatile T[]> : public true_type
{};

template <typename T>
struct is_array<volatile T[]> : public true_type
{};

} // namespace traits
} // namespace vx
