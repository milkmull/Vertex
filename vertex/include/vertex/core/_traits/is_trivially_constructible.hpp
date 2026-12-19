#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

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
