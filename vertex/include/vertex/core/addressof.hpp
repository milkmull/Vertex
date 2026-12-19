#pragma once

#include "vertex/config/feature_detection.hpp"

#if defined(_MSC_FULL_VER) && _MSC_FULL_VER >= 190024215 // VS2015 Update 3
    #define VX_DETAIL_MEM_HAVE_BUILTIN_ADDRESSOF 1
#elif defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 7
    #define VX_DETAIL_MEM_HAVE_BUILTIN_ADDRESSOF 1
#elif VX_HAS_BUILTIN(__builtin_addressof)
    #define VX_DETAIL_MEM_HAVE_BUILTIN_ADDRESSOF 1
#endif

#if VX_DETAIL_MEM_HAVE_BUILTIN_ADDRESSOF
    #define VX_MEM_ADDRESSOF_CONSTEXPR constexpr
#else
    #define VX_MEM_ADDRESSOF_CONSTEXPR
#endif

namespace vx {
namespace mem {

#if VX_DETAIL_MEM_HAVE_BUILTIN_ADDRESSOF

template <typename T>
VX_MEM_ADDRESSOF_CONSTEXPR T* addressof(T& o) noexcept
{
    return __builtin_addressof(o);
}

#else

namespace detail {

// Wrapper that converts to T&. Only exists so overload resolution below can
// tell function types apart from object types (see addressof_get).
template <typename T>
class addressof_ref
{
public:

    addressof_ref(T& o) noexcept : m_o(o)
    {}

    operator T&() const noexcept
    {
        return m_o;
    }

    addressof_ref& operator=(const addressof_ref&) = delete;

private:

    T& m_o;
};

template <typename T>
struct addressof_get
{
    // Objects: bypass any overloaded operator&.
    static T* get(T& o, long) noexcept
    {
        return reinterpret_cast<T*>(&const_cast<char&>(reinterpret_cast<const volatile char&>(o)));
    }

    // Functions: addressof_ref<F> converts to F&, which decays to F*, so
    // this overload is viable (and preferred via int) only for function
    // types, where the char& reinterpret_cast above would be ill-formed.
    static T* get(T* p, int) noexcept
    {
        return p;
    }
};

} // namespace detail

template <typename T>
inline T* addressof(T& o) noexcept
{
    return detail::addressof_get<T>::get(detail::addressof_ref<T>(o), 0);
}

#endif

// Taking the address of a temporary is almost always a bug.
template <typename T>
const T* addressof(const T&&) = delete;

} // namespace mem
} // namespace vx
