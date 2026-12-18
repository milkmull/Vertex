#pragma once

#include "vertex/core/_traits/enable_if.hpp"
#include "vertex/core/_traits/is_same.hpp"

namespace vx {
namespace traits {

#define VX_TRAITS_REQUIRES_TYPE(...) typename ::vx::traits::enable_if<(__VA_ARGS__), void>::type
#define VX_TRAITS_REQUIRES(...)      typename ::vx::traits::enable_if<(__VA_ARGS__), int>::type = 0
#define VX_TRAITS_FN_REQUIRES(...)   template <typename _dummy = void, VX_TRAITS_REQUIRES(::vx::traits::is_same<_dummy, _dummy>::value && (__VA_ARGS__))>

} // namespace traits
} // namespace vx
