#pragma once

#include "vertex/core/traits/_config/intrinsics.hpp"
#include "vertex/core/traits/bool_constant.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_STANDARD_LAYOUT)

template <typename T>
struct is_standard_layout : public bool_constant<VX_DETAIL_TRAITS_IS_STANDARD_LAYOUT(T)>
{};

#else

template <typename T>
struct is_standard_layout : public false_type
{};

#endif

} // namespace traits
} // namespace vx
