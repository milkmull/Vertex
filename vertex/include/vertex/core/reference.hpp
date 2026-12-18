#pragma once

#include "vertex/core/_traits/fwd/reference_wrapper.hpp"
#include "vertex/core/_traits/invoke_result.hpp"
#include "vertex/core/_traits/is_nothrow_invocable.hpp"
#include "vertex/core/_traits/is_reference_wrapper.hpp"
#include "vertex/core/_traits/unwrap_reference.hpp"
#include "vertex/core/addressof.hpp"
#include "vertex/core/invoke.hpp"

namespace vx {

template <typename T>
class reference_wrapper
{
public:

    using type = T;

    reference_wrapper(T& ref) noexcept
        : m_ptr(addressof(ref))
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

//------------------------------------------------------------------------------
// ref / cref
//------------------------------------------------------------------------------

template <typename T>
reference_wrapper<T> ref(T& value) noexcept
{
    return reference_wrapper<T>(value);
}

template <typename T>
void ref(const T&&) = delete;

// ref(ref(x)) is ref(x), not a wrapper of a wrapper.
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
