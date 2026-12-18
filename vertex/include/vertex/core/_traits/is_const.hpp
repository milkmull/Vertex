#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_const : public false_type
{};

//==============================================================================

template <typename T>
struct is_const<const T> : public true_type
{};

//==============================================================================

template <typename T, std::size_t N>
struct is_const<const T[N]> : public true_type
{};

template <typename T>
struct is_const<const T[]> : public true_type
{};

} // namespace traits
} // namespace vx
