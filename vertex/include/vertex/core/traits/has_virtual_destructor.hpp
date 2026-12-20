#pragma once

#include "vertex/core/traits/_config/intrinsics.hpp"
#include "vertex/core/traits/bool_constant.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_HAS_VIRTUAL_DESTRUCTOR)

template <typename T>
struct has_virtual_destructor : bool_constant<VX_DETAIL_TRAITS_HAS_VIRTUAL_DESTRUCTOR(T)>
{};

#else

template <typename T>
struct has_virtual_destructor : public false_type
{};

#endif

} // namespace traits
} // namespace vx
