#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_POLYMORPHIC)

template <typename T>
struct is_polymorphic : public bool_constant<VX_DETAIL_TRAITS_IS_POLYMORPHIC(T)>
{};

#else

template <typename T>
struct is_polymorphic
{
    static_assert(always_false<T>::value, "no is_polymorphic available");
};

#endif

} // namespace traits
} // namespace vx
