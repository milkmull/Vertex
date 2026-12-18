#pragma once

#include "vertex/core/_traits/remove_cv_ref.hpp"

namespace vx {
namespace traits {

#define VX_TRAITS_STRIP_T(T) typename ::vx::traits::remove_cv_ref<T>::type

} // namespace traits
} // namespace vx
