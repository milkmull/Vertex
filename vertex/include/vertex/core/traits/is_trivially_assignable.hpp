#pragma once

#include "vertex/core/traits/_config/intrinsics.hpp"
#include "vertex/core/traits/bool_constant.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_ASSIGNABLE)

template <typename T, typename U>
struct is_trivially_assignable : bool_constant<VX_DETAIL_TRAITS_IS_TRIVIALLY_ASSIGNABLE(T, U)>
{};

#else

template <typename T, typename U>
struct is_trivially_assignable : public false_type
{};

#endif

} // namespace traits
} // namespace vx
