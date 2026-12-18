#pragma once

#include "vertex/core/types.hpp"
#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T>
struct remove_all_extents
{
    using type = T;
};

//==============================================================================

template <typename T, size_t N>
struct remove_all_extents<T[N]> : public remove_all_extents<T>
{};

template <typename T, size_t N>
struct remove_all_extents<const T[N]> : public remove_all_extents<const T>
{};

template <typename T, size_t N>
struct remove_all_extents<volatile T[N]> : public remove_all_extents<volatile T>
{};

template <typename T, size_t N>
struct remove_all_extents<const volatile T[N]> : public remove_all_extents<const volatile T>
{};

//==============================================================================

template <typename T>
struct remove_all_extents<T[]> : public remove_all_extents<T>
{};

template <typename T>
struct remove_all_extents<const T[]> : public remove_all_extents<const T>
{};

template <typename T>
struct remove_all_extents<volatile T[]> : public remove_all_extents<volatile T>
{};

template <typename T>
struct remove_all_extents<const volatile T[]> : public remove_all_extents<const volatile T>
{};

//==============================================================================

template <typename T>
using remove_all_extents_t = typename remove_all_extents<T>::type;

} // namespace traits
} // namespace vx
