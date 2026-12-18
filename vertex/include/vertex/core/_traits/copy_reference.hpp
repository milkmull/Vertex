#pragma once

#include "vertex/core/_traits/add_lvalue_reference.hpp"
#include "vertex/core/_traits/add_rvalue_reference.hpp"
#include "vertex/core/_traits/conditional.hpp"
#include "vertex/core/_traits/is_rvalue_reference.hpp"

namespace vx {
namespace traits {

template <class T, class U>
struct copy_reference
{
    using type = typename conditional<is_rvalue_reference<U>::value,
        typename add_rvalue_reference<T>::type,
        typename conditional<is_lvalue_reference<U>::value,
            typename add_lvalue_reference<T>::type,
            T>::type>::type;
};

//==============================================================================

template <class T, class U>
using copy_reference_t = typename copy_reference<T, U>::type;

} // namespace traits
} // namespace vx
