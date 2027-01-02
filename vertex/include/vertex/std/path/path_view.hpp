#pragma once

#include "vertex/base/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/std/path/_common/path_base.hpp"
#include "vertex/std/string/string_view.hpp"
#include "vertex/std/traits/string_traits.hpp"

namespace vx {

// A path that someone else owns. Not null-terminated, see cpath_view.
template <typename T>
class basic_path_view : public detail::path_base<basic_path_view<T>, T, basic_path_view<T>>
{
public:

    using value_type = T;

    constexpr basic_path_view() noexcept = default;

    constexpr basic_path_view(const T* s) noexcept
        : m_view(s)
    {}

    basic_path_view(decltype(nullptr)) = delete;

    constexpr basic_path_view(const T* s, size_t count) noexcept
        : m_view(s, count)
    {}

    template <typename S, VX_REQUIRES(traits::is_string_of<S, T>::value)>
    constexpr basic_path_view(const S& s) noexcept
        : m_view(s.data(), s.size())
    {}

    constexpr const T* data() const noexcept
    {
        return m_view.data();
    }

    constexpr size_t size() const noexcept
    {
        return m_view.size();
    }

    constexpr str::basic_string_view<T> native() const noexcept
    {
        return m_view;
    }

private:

    str::basic_string_view<T> m_view;
};

using path_view = basic_path_view<os::native_char>;

} // namespace vx
