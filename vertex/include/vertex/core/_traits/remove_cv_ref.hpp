#pragma once

#include "vertex/core/_traits/remove_cv.hpp"
#include "vertex/core/_traits/remove_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct remove_cv_ref : remove_cv<typename remove_reference<T>::type>
{};

//==============================================================================

template <typename T>
using remove_cv_ref_t = typename remove_cv_ref<T>::type;

} // namespace traits
} // namespace vx
