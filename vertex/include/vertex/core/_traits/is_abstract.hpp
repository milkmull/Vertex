#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_ABSTRACT)

template <typename T>
struct is_abstract : public bool_constant<VX_DETAIL_TRAITS_IS_ABSTRACT(T)>
{};

#else

template <typename T>
struct is_abstract
{
    static_assert(always_false<T>::value, "no is_abstract available");
};

#endif

} // namespace traits
} // namespace vx
