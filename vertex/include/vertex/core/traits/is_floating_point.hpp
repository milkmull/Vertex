#pragma once

#include "vertex/core/traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <class T>
struct is_floating_point : public false_type
{};

//==============================================================================

template <class T>
struct is_floating_point<const T> : public is_floating_point<T>
{};

template <class T>
struct is_floating_point<volatile const T> : public is_floating_point<T>
{};

template <class T>
struct is_floating_point<volatile T> : public is_floating_point<T>
{};

//==============================================================================

template <>
struct is_floating_point<float> : public true_type
{};

template <>
struct is_floating_point<double> : public true_type
{};

template <>
struct is_floating_point<long double> : public true_type
{};

//==============================================================================

template <typename T>
using is_float = is_floating_point<T>;

} // namespace traits
} // namespace vx
