#pragma once

#include "vertex/config/feature_detection.hpp"
#include "vertex/core/type_traits.hpp"

#if defined(_MSC_VER) && !defined(__clang__) && _MSC_VER >= 1920 && defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
    #define VX_DETAIL_MEM_HAVE_BUILTIN_LAUNDER 1
#elif defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 7
    #define VX_DETAIL_MEM_HAVE_BUILTIN_LAUNDER 1
#elif VX_HAS_BUILTIN(__builtin_launder)
    #define VX_DETAIL_MEM_HAVE_BUILTIN_LAUNDER 1
#endif

namespace vx {
namespace mem {

template <typename T>
constexpr T* launder(T* p) noexcept
{
    static_assert(!traits::is_function<T>::value, "launder: T must be an object type");
    static_assert(!traits::is_void<T>::value, "launder: T must not be void");

#if VX_DETAIL_MEM_HAVE_BUILTIN_LAUNDER
    return __builtin_launder(p);
#else
    // No builtin available: pre-C++17 code behaved as an identity here.
    return p;
#endif
}

} // namespace mem
} // namespace vx
