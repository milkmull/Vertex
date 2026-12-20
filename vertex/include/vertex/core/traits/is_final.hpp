#pragma once

#include "vertex/core/traits/_config/intrinsics.hpp"
#include "vertex/core/traits/bool_constant.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_FINAL)

template <typename T>
struct is_final : public bool_constant<VX_DETAIL_TRAITS_IS_FINAL(T)>
{};

#else

template <typename T>
struct is_final : public false_type
{};

#endif

} // namespace traits
} // namespace vx
