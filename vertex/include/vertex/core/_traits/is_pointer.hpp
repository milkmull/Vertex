#pragma once

#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_pointer : public false_type
{};

//=========================================================================

template <typename T>
struct is_pointer<T*> : public true_type
{};

template <typename T>
struct is_pointer<T* const> : public true_type
{};

template <typename T>
struct is_pointer<T* const volatile> : public true_type
{};

template <typename T>
struct is_pointer<T* volatile> : public true_type
{};

//=========================================================================

template <typename T>
struct is_pointer<const T> : public is_pointer<T>
{};

template <typename T>
struct is_pointer<const volatile T> : public is_pointer<T>
{};

template <typename T>
struct is_pointer<volatile T> : public is_pointer<T>
{};

} // namespace traits
} // namespace vx
