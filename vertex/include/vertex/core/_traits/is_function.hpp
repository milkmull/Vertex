#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_const.hpp"
#include "vertex/core/_traits/is_reference.hpp"

//=========================================================================
// is_function<T>
//
// True if T is a function type (including variadic, cv-qualified,
// ref-qualified, noexcept, and calling-convention-annotated function types).
// False for everything else, including pointers and references to functions.
//
// How it works
// ------------
// Two rules of the language do all of the work:
//
//   1. Applying const to a function type is ignored. For a function type F,
//      `const F` is the same type as `F`, so it is never const-qualified.
//
//   2. Applying const to a reference type is also ignored. `const (U&)` is
//      just `U&`.
//
// For every other kind of type, adding const produces a const-qualified type:
// scalars, class types, unions, enums, arrays (const applies to the elements),
// void, and pointers (the pointer itself becomes const).
//
// So "const T is not const" can only happen for function types and reference
// types. References are easy to exclude on their own, and whatever is left
// must be a function type:
//=========================================================================

namespace vx {
namespace traits {

template <typename T>
struct is_function : public bool_constant<!detail::is_const<const T>::value && !detail::is_reference<T>::value>
{};

} // namespace traits
} // namespace vx
