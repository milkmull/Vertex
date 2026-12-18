#pragma once

#include "vertex/core/_traits/add_lvalue_reference.hpp"
#include "vertex/core/_traits/add_rvalue_reference.hpp"
#include "vertex/core/_traits/conditional.hpp"
#include "vertex/core/_traits/is_rvalue_reference.hpp"

namespace vx {
namespace traits {

template <typename From, typename To>
struct copy_reference
{
    using type = typename conditional<is_rvalue_reference<From>::value,
        typename add_rvalue_reference<To>::type,
        typename conditional<is_lvalue_reference<From>::value,
            typename add_lvalue_reference<To>::type,
            To>::type>::type;
};

//==============================================================================

template <typename From, typename To>
using copy_reference_t = typename copy_reference<From, To>::type;

} // namespace traits
} // namespace vx
