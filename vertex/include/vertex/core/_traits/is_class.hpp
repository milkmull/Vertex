#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_CLASS)

template <typename T>
struct is_class : public bool_constant<VX_DETAIL_TRAITS_IS_CLASS(T)>
{};

#else

template <typename T>
struct is_class
{
    static_assert(always_false<T>::value, "no is_class available");
};

#endif

} // namespace traits
} // namespace vx
