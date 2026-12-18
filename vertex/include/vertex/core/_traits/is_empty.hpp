#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_EMPTY)

template <typename T>
struct is_empty : public bool_constant<VX_DETAIL_TRAITS_IS_EMPTY(T)>
{};

#else

template <typename T>
struct is_empty
{
    static_assert(always_false<T>::value, "no is_empty available");
};

#endif

} // namespace traits
} // namespace vx
