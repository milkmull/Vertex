#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_NOTHROW_CONVERTIBLE)

template <typename T>
struct is_nothrow_convertible : public bool_constant<VX_DETAIL_TRAITS_IS_NOTHROW_CONVERTIBLE(T)>
{};

#else

template <typename T>
struct is_nothrow_convertible
{
    static_assert(always_false<T>::value, "no is_nothrow_convertible available");
};

#endif

} // namespace traits
} // namespace vx
