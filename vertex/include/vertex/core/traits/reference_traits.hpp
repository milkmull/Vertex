#pragma once

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/decay.hpp"

namespace vx {

// Defined in vertex/core/functional/reference.hpp
template <typename T>
class reference_wrapper;

namespace traits {

template <typename T>
struct is_reference_wrapper : false_type
{};

template <typename T>
struct is_reference_wrapper<vx::reference_wrapper<T>> : true_type
{};

// reference_wrapper<U> -> U&, anything else -> T
template <typename T>
struct unwrap_reference
{
    using type = T;
};

template <typename T>
struct unwrap_reference<vx::reference_wrapper<T>>
{
    using type = T&;
};

template <typename T>
using unwrap_reference_t = typename unwrap_reference<T>::type;

template <typename T>
using unwrap_ref_decay_t = unwrap_reference_t<decay_t<T>>;

} // namespace traits
} // namespace vx
