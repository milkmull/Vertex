#pragma once

#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_rvalue_reference : public false_type
{};

//=========================================================================

template <typename T>
struct is_rvalue_reference<T&&> : public true_type
{};

} // namespace traits
} // namespace vx
