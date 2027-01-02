#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/integral_constant.hpp"
#include "vertex/base/traits/_config/intrinsics.hpp"
#include "vertex/base/traits/is_complete.hpp"
#include "vertex/base/traits/is_function.hpp"
#include "vertex/base/traits/is_void.hpp"
#include "vertex/base/traits/remove_all_extents.hpp"
#include "vertex/base/traits/remove_reference.hpp"
#include "vertex/base/types.hpp"

namespace vx {
namespace traits {
namespace detail {

// Standard precondition: T must be a complete object type, an array of
// complete elements, or a reference to one. void and function types have no
// alignment. An array of unknown bound is fine, since alignof looks through
// the extents to the element type.
template <typename T>
struct alignment_of_check
{
    static_assert(!is_void<typename remove_reference<T>::type>::value,
        "alignment_of requires a type with an alignment, not void");
    static_assert(!is_function<typename remove_reference<T>::type>::value,
        "alignment_of requires a type with an alignment, not a function type");
    static_assert(is_complete<typename remove_all_extents<typename remove_reference<T>::type>::type>::value,
        "alignment_of requires a complete type");
};

#if defined(VX_DETAIL_TRAITS_ALIGNMENT_OF)
    #define VX_DETAIL_TRAITS_ALIGNMENT_OF_VALUE(T) VX_DETAIL_TRAITS_ALIGNMENT_OF(T)
#else
    // alignof is standard C++11, so this is always available. It is the
    // fallback where the intrinsic is withheld (GCC on 32-bit unix, MSVC).
    #define VX_DETAIL_TRAITS_ALIGNMENT_OF_VALUE(T) alignof(T)
#endif

} // namespace detail

template <typename T>
struct alignment_of : private detail::alignment_of_check<T>, public integral_constant<size_t, VX_DETAIL_TRAITS_ALIGNMENT_OF_VALUE(T)>
{};

#undef VX_DETAIL_TRAITS_ALIGNMENT_OF_VALUE

} // namespace traits
} // namespace vx
