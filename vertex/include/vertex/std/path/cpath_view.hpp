#pragma once

#include "vertex/base/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/std/path/_common/path_base.hpp"
#include "vertex/std/path/path_view.hpp"
#include "vertex/std/string/cstring_view.hpp"
#include "vertex/std/traits/string_traits.hpp"

namespace vx {

// A null-terminated path that someone else owns, to give to the system without a copy
template <typename T>
class basic_cpath_view : public detail::path_base<basic_cpath_view<T>, T, basic_cpath_view<T>>
{
public:

    using value_type = T;

    constexpr basic_cpath_view() noexcept = default;

    constexpr basic_cpath_view(const T* s) noexcept
        : m_view(s)
    {}

    basic_cpath_view(decltype(nullptr)) = delete;

    // s[count] must be the null
    constexpr basic_cpath_view(const T* s, size_t count) noexcept
        : m_view(s, count)
    {}

    template <typename S, VX_REQUIRES(traits::is_string_of<S, T>::value&& traits::is_null_terminated_string_like<S>::value)>
    constexpr basic_cpath_view(const S& s) noexcept
        : m_view(s.c_str(), s.size())
    {}

    constexpr operator basic_path_view<T>() const noexcept
    {
        return basic_path_view<T>(data(), size());
    }

    constexpr const T* data() const noexcept
    {
        return m_view.data();
    }

    constexpr const T* c_str() const noexcept
    {
        return m_view.c_str();
    }

    constexpr size_t size() const noexcept
    {
        return m_view.size();
    }

    constexpr str::basic_cstring_view<T> native() const noexcept
    {
        return m_view;
    }

private:

    str::basic_cstring_view<T> m_view;
};

using cpath_view = basic_cpath_view<os::native_char>;

} // namespace vx
