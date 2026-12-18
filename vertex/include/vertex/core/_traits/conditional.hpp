#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/intrinsics.hpp"

namespace vx {
namespace traits {

template <bool b, typename T, typename U>
struct conditional
{
    using type = T;
};

template <typename T, typename U>
struct conditional<false, T, U>
{
    using type = U;
};

//==============================================================================

template <bool b, typename T, typename U>
using conditional_t = typename conditional<b, T, U>::type;

} // namespace traits
} // namespace vx
