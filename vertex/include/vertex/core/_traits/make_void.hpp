#pragma once

#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

// clang-format off

template <typename = void,
          typename = void,
          typename = void,
          typename = void,
          typename = void>
struct make_void
{
    using type = void;
};

//==============================================================================

template <typename A = void,
          typename B = void,
          typename C = void,
          typename D = void,
          typename E = void>
using void_t = typename make_void<A, B, C, D, E>::type;

// clang-format on

} // namespace traits
} // namespace vx
