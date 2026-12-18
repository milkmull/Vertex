#pragma once

#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <typename T>
struct remove_cv
{
    using type = T;
};

template <typename T>
struct remove_cv<const T>
{
    using type = T;
};

template <typename T>
struct remove_cv<volatile T>
{
    using type = T;
};

template <typename T>
struct remove_cv<const volatile T>
{
    using type = T;
};

//==============================================================================

template <typename T, std::size_t N>
struct remove_cv<const T[N]>
{
    using type = T[N];
};

template <typename T, std::size_t N>
struct remove_cv<const volatile T[N]>
{
    using type = T[N];
};

template <typename T, std::size_t N>
struct remove_cv<volatile T[N]>
{
    using type = T[N];
};

template <typename T>
struct remove_cv<const T[]>
{
    using type = T[];
};

template <typename T>
struct remove_cv<const volatile T[]>
{
    using type = T[];
};

template <typename T>
struct remove_cv<volatile T[]>
{
    using type = T[];
};

//==============================================================================

template <typename T>
using remove_cv_t = typename remove_cv<T>::type;

} // namespace traits
} // namespace vx
