#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/intrinsics.hpp"
#include "vertex/core/_traits/is_scalar.hpp"
#include "vertex/core/_traits/is_void.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_IS_POD)

template <typename T>
struct is_pod : public bool_constant<VX_DETAIL_TRAITS_IS_POD(T)>
{};

template <typename T>
struct is_pod : public bool_constant<is_scalar<T>::value || is_void<T>::value || VX_DETAIL_TRAITS_IS_POD(T)>
{};

template <typename T, size_t N>
struct is_pod<T[N]> : public is_pod<T>
{};

#else

template <typename T>
struct is_pod
{
    static_assert(always_false<T>::value, "no is_pod available");
};

#endif

//==============================================================================

template <>
struct is_pod<void> : public true_type
{};

template <>
struct is_pod<const void> : public true_type
{};

template <>
struct is_pod<const volatile void> : public true_type
{};

template <>
struct is_pod<volatile void> : public true_type
{};

} // namespace traits
} // namespace vx
