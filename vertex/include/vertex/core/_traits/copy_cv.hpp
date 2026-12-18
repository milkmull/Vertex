#pragma once

#include "vertex/core/_traits/add_const.hpp"
#include "vertex/core/_traits/add_volatile.hpp"
#include "vertex/core/_traits/conditional.hpp"
#include "vertex/core/_traits/is_const.hpp"
#include "vertex/core/_traits/is_volatile.hpp"

namespace vx {
namespace traits {

template <typename T, typename U>
struct copy_cv
{
private:

    using CT = typename conditional<is_const<U>::value, typename add_const<T>::type, T>::type;

public:

    using type = typename conditional<is_volatile<U>::value, typename add_volatile<CT>::type, CT>::type;
};

//==============================================================================

template <typename T, typename U>
using copy_cv_t = typename copy_cv<T, U>::type;

} // namespace traits
} // namespace vx
