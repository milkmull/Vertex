#pragma once

#include "vertex/core/traits/_config/intrinsics.hpp"
#include "vertex/core/traits/bool_constant.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_AGGREGATE)

template <typename T>
struct is_aggregate : public bool_constant<VX_DETAIL_TRAITS_IS_AGGREGATE(T)>
{};

#else

// unknown, so nothing is treated as one
template <typename T>
struct is_aggregate : public false_type
{};

#endif

} // namespace traits
} // namespace vx
