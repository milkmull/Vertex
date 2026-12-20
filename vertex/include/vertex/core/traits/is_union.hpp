#pragma once

#include "vertex/core/traits/_config/intrinsics.hpp"
#include "vertex/core/traits/bool_constant.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_UNION)

template <typename T>
struct is_union : public bool_constant<VX_DETAIL_TRAITS_IS_UNION(T)>
{};

#else

template <typename T>
struct is_union : public false_type
{};

#endif

} // namespace traits
} // namespace vx
