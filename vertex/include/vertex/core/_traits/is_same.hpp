#pragma once

#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T, typename U>
struct is_same : public false_type
{};

template <typename T>
struct is_same<T, T> : public true_type
{};

//=============================================================================

template <typename T>
struct is_true : is_same<T, true_type>
{};

template <typename T>
struct is_false : is_same<T, false_type>
{};

} // namespace traits
} // namespace vx
