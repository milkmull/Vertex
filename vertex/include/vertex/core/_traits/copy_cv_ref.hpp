#pragma once

#include "vertex/core/_traits/copy_cv.hpp"
#include "vertex/core/_traits/copy_reference.hpp"
#include "vertex/core/_traits/remove_reference.hpp"

namespace vx {
namespace traits {

template <class T, class U>
struct copy_cv_ref
{
    using type = typename copy_reference<typename copy_cv<T, typename remove_reference<U>::type>::type, U>::type;
};

//==============================================================================

template <class T, class U>
using copy_cv_ref_t = typename copy_cv_ref<T, U>::type;

} // namespace traits
} // namespace vx
