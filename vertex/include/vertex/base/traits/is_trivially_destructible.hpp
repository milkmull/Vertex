#pragma once

#include "vertex/base/traits/_config/intrinsics.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/is_destructible.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_DESTRUCTIBLE)

template <typename T>
struct is_trivially_destructible : bool_constant<VX_DETAIL_TRAITS_IS_TRIVIALLY_DESTRUCTIBLE(T)>
{};

#else

template <typename T>
struct is_trivially_destructible : public false_type
{};

#endif

} // namespace traits
} // namespace vx
