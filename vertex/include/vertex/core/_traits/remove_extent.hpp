#pragma once

#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <typename T>
struct remove_extent
{
    using type = T;
};

//==============================================================================

template <typename T, size_t N>
struct remove_extent<T[N]>
{
    using type = T;
};

template <typename T, size_t N>
struct remove_extent<const T[N]>
{
    using type = const T;
};

template <typename T, size_t N>
struct remove_extent<volatile T[N]>
{
    using type = volatile T;
};

template <typename T, size_t N>
struct remove_extent<const volatile T[N]>
{
    using type = const volatile T;
};

//==============================================================================

template <typename T>
struct remove_extent<T[]>
{
    using type = T;
};

template <typename T>
struct remove_extent<const T[]>
{
    using type = const T;
};

template <typename T>
struct remove_extent<volatile T[]>
{
    using type = volatile T;
};

template <typename T>
struct remove_extent<const volatile T[]>
{
    using type = const volatile T;
};

//==============================================================================

template <typename T>
using remove_extent_t = typename remove_extent<T>::type;

} // namespace traits
} // namespace vx
