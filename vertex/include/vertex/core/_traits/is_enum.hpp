#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_ENUM)

template <typename T>
struct is_enum : public bool_constant<VX_DETAIL_TRAITS_IS_ENUM(T)>
{};

#else

template <typename T>
struct is_enum
{
    static_assert(always_false<T>::value, "no is_enum available");
};

#endif

} // namespace traits
} // namespace vx
