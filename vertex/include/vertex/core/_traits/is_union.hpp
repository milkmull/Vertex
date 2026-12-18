#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_UNION)

template <typename T>
struct is_union : public bool_constant<VX_DETAIL_TRAITS_IS_UNION(T)>
{};

#else

template <typename T>
struct is_union
{
    static_assert(always_false<T>::value, "no is_union available");
};

#endif

} // namespace traits
} // namespace vx
