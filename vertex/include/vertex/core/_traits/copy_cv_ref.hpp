#pragma once

#include "vertex/core/_traits/copy_cv.hpp"
#include "vertex/core/_traits/copy_reference.hpp"
#include "vertex/core/_traits/remove_reference.hpp"

namespace vx {
namespace traits {

template <typename From, typename To>
struct copy_cv_ref
{
    using type = typename copy_reference<From, typename copy_cv<typename remove_reference<From>::type, To>::type>::type;
};

//==============================================================================

template <typename From, typename To>
using copy_cv_ref_t = typename copy_cv_ref<From, To>::type;

} // namespace traits
} // namespace vx
