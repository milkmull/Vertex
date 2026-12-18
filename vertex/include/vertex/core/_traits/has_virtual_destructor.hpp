#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_HAS_VIRTUAL_DESTRUCTOR)

template <typename T>
struct has_virtual_destructor : bool_constant<VX_DETAIL_TRAITS_HAS_VIRTUAL_DESTRUCTOR(T)>
{};

#else

template <typename T>
struct has_virtual_destructor
{
    static_assert(always_false<T>::value, "no has_virtual_destructor available");
};

#endif

} // namespace traits
} // namespace vx
