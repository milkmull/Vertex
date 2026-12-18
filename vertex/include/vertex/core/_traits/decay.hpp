#pragma once

#include "vertex/core/_traits/is_array.hpp"
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/_traits/remove_cv.hpp"
#include "vertex/core/_traits/remove_extent.hpp"
#include "vertex/core/_traits/remove_reference.hpp"

namespace vx {
namespace traits {

namespace detail {

template <typename T, bool Array, bool Function>
struct decay_impl
{
    using type = typename remove_cv<T>::type;
};

template <typename T>
struct decay_impl<T, true, false>
{
    using type = typename remove_extent<T>::type*;
};

template <typename T>
struct decay_impl<T, false, true>
{
    using type = T*;
};

} // namespace detail

//==============================================================================

template <typename T>
struct decay
{
private:

    using D = typename remove_reference<T>::type;

public:

    using type = typename detail::decay_impl<D, is_array<D>::value, is_function<D>::value>::type;
};

//==============================================================================

template <typename T>
using decay_t = typename decay<T>::type;

} // namespace traits
} // namespace vx
