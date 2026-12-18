#pragma once

#include "vertex/core/_traits/integral_constant.hpp"

namespace vx {
namespace traits {

template <bool B>
using bool_constant = integral_constant<bool, B>;

using true_type = bool_constant<true>;
using false_type = bool_constant<false>;

template <typename>
struct always_false : public false_type
{};

} // namespace traits
} // namespace vx
