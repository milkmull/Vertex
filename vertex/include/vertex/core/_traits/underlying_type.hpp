#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_complete.hpp"
#include "vertex/core/_traits/is_enum.hpp"

namespace vx {
namespace traits {

#if defined(VX_DETAIL_TRAITS_UNDERLYING_TYPE)

namespace detail {

template <typename T>
struct underlying_type_check
{
    static_assert(is_enum<T>::value,
        "underlying_type requires an enumeration type");
    static_assert(is_complete<T>::value,
        "underlying_type requires a complete enumeration type");
};

} // namespace detail

template <typename T>
struct underlying_type : private detail::underlying_type_check<T>
{
    using type = VX_DETAIL_TRAITS_UNDERLYING_TYPE(T);
};

#else

// No portable fallback exists: the underlying type is chosen by the compiler
// and not exposed by the language. Fails only when instantiated.
template <typename T>
struct underlying_type
{
    static_assert(always_false<T>::value,
        "underlying_type requires compiler support (__underlying_type)");
};

#endif

template <typename T>
using underlying_type_t = typename underlying_type<T>::type;

} // namespace traits
} // namespace vx
