#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_ASSIGNABLE)

template <typename T, typename U>
struct is_trivially_assignable : bool_constant<VX_DETAIL_TRAITS_IS_TRIVIALLY_ASSIGNABLE(T, U)>
{};

#else

template <typename T, typename U>
struct is_trivially_assignable
{
    static_assert(always_false<T>::value, "no is_trivially_assignable available");
};

#endif

} // namespace traits
} // namespace vx
