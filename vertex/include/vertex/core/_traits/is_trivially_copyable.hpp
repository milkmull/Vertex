#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_TRIVIALLY_COPYABLE)

template <typename T>
struct is_trivially_copyable : public bool_constant<VX_DETAIL_TRAITS_IS_TRIVIALLY_COPYABLE(T)>
{};

#else

template <typename T>
struct is_trivially_copyable
{
    static_assert(always_false<T>::value, "no is_trivially_copyable available");
};

#endif

} // namespace traits
} // namespace vx
