#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/config/cxx_features.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_null_pointer : public bool_constant<false>
{};

#if VX_HAVE_NULLPTR_T
template <>
struct is_null_pointer<decltype(nullptr)> : public bool_constant<true>
{};
#endif

//=========================================================================

template <typename T>
struct is_null_pointer<const T> : public is_null_pointer<T>
{};

template <typename T>
struct is_null_pointer<volatile T> : public is_null_pointer<T>
{};

template <typename T>
struct is_null_pointer<const volatile T> : public is_null_pointer<T>
{};

} // namespace traits
} // namespace vx
