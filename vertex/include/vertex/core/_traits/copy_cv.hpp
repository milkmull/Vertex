#pragma once

#include "vertex/core/_traits/add_const.hpp"
#include "vertex/core/_traits/add_volatile.hpp"
#include "vertex/core/_traits/conditional.hpp"
#include "vertex/core/_traits/is_const.hpp"
#include "vertex/core/_traits/is_volatile.hpp"

namespace vx {
namespace traits {

template <typename From, typename To>
struct copy_cv
{
private:

    using CT = typename conditional<is_const<From>::value, typename add_const<To>::type, To>::type;

public:

    using type = typename conditional<is_volatile<From>::value, typename add_volatile<CT>::type, CT>::type;
};

//==============================================================================

template <typename From, typename To>
using copy_cv_t = typename copy_cv<From, To>::type;

} // namespace traits
} // namespace vx
