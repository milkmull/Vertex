#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_FINAL)

template <typename T>
struct is_final : public bool_constant<VX_DETAIL_TRAITS_IS_FINAL(T)>
{};

#else

template <typename T>
struct is_final
{
    static_assert(always_false<T>::value, "no is_final available");
};

#endif

} // namespace traits
} // namespace vx
