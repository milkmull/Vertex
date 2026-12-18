#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_destructible.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_DESTRUCTIBLE)

template <typename T>
struct is_trivially_destructible : bool_constant<VX_DETAIL_TRAITS_IS_TRIVIALLY_DESTRUCTIBLE(T)>
{};

#else

template <typename T>
struct is_trivially_destructible
{
    static_assert(always_false<T>::value, "no is_trivially_destructible available");
};

#endif

} // namespace traits
} // namespace vx
