#pragma once

#include "vertex/core/memory/addressof.hpp"
#include "vertex/core/functional/invoke.hpp"
#include "vertex/core/traits/reference_traits.hpp"
#include "vertex/core/type_traits.hpp"

namespace vx {

template <typename T>
class reference_wrapper
{
public:

    using type = T;

    reference_wrapper(T& ref) noexcept
        : m_ptr(mem::addressof(ref))
    {}

    // Binding to a temporary would dangle. For T = const U this also rejects
    // const U&& and plain rvalues of U.
    reference_wrapper(T&&) = delete;

    reference_wrapper(const reference_wrapper&) = default;
    reference_wrapper& operator=(const reference_wrapper&) = default;

    operator T&() const noexcept
    {
        return *m_ptr;
    }

    T& get() const noexcept
    {
        return *m_ptr;
    }

    // Member template, so reference_wrapper<IncompleteType> can still be
    // instantiated as a class. SFINAE-friendly through invoke_result_t.
    template <typename... Args>
    traits::invoke_result_t<T&, Args...> operator()(Args&&... args) const noexcept(traits::is_nothrow_invocable<T&, Args...>::value)
    {
        return vx::invoke(get(), static_cast<Args&&>(args)...);
    }

private:

    T* m_ptr;
};

//=============================================================================
// ref / cref
//=============================================================================

template <typename T>
traits::enable_if_t<!traits::is_reference_wrapper<T>::value,
    reference_wrapper<T>>
    ref(T& value) noexcept
{
    return reference_wrapper<T>(value);
}

template <typename T>
void ref(const T&&) = delete;

// Existing reference_wrapper: return it unchanged.
template <typename T>
reference_wrapper<T> ref(reference_wrapper<T> value) noexcept
{
    return value;
}

template <typename T>
reference_wrapper<const T> cref(const T& value) noexcept
{
    return reference_wrapper<const T>(value);
}

template <typename T>
void cref(const T&&) = delete;

template <typename T>
reference_wrapper<const T> cref(reference_wrapper<T> value) noexcept
{
    return reference_wrapper<const T>(value.get());
}

} // namespace vx
