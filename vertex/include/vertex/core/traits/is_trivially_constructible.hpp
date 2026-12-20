#pragma once

#include "vertex/core/traits/_config/intrinsics.hpp"
#include "vertex/core/traits/bool_constant.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_CONSTRUCTIBLE)

template <typename T, typename... Args>
struct is_trivially_constructible : bool_constant<VX_DETAIL_TRAITS_IS_TRIVIALLY_CONSTRUCTIBLE(T, Args...)>
{};

#else

template <typename T, typename... Args>
struct is_trivially_constructible : public false_type
{};

#endif

} // namespace traits
} // namespace vx
