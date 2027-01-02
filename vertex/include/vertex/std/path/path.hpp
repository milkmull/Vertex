#pragma once

#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/error/verify.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/std/path/_common/path_base.hpp"
#include "vertex/std/path/cpath_view.hpp"
#include "vertex/std/path/path_view.hpp"
#include "vertex/std/string/string.hpp"
#include "vertex/std/string/string_arg.hpp"

namespace vx {

// Owns a path. Works like std::filesystem::path.
//
// Takes any kind of string or path, and converts it if it has other characters. Constructors and
// operators can't report a failure, so there it is fatal: no memory, or text that can't be
// converted. Use create(), assign(), append() and concat() to handle the error, such as for text
// from outside of the program. If they fail, the path does not change.
//
// Like the views, filename() and the others point into the path. Don't use them on a temporary.
template <typename T, typename Allocator>
class basic_path : public detail::path_base<basic_path<T, Allocator>, T, basic_cpath_view<T>>
{
    template <typename S>
    struct is_source
    {
        static constexpr bool value = traits::is_string_arg<S>::value && !traits::is_same<S, basic_path>::value;
    };

    template <typename S>
    using arg = str::string_view_arg<T, S>;

public:

    using value_type = T;
    using allocator_type = Allocator;
    using string_type = str::basic_string<T, Allocator>;

    //=========================================================================
    // construction
    //=========================================================================

    basic_path() = default;

    explicit basic_path(const allocator_type& alloc)
        : m_string(alloc)
    {}

    basic_path(string_type&& s) noexcept
        : m_string(vx::move(s))
    {}

    template <typename S, VX_REQUIRES(is_source<S>::value)>
    basic_path(const S& s, const allocator_type& alloc = allocator_type())
        : m_string(alloc)
    {
        const auto ok = assign(s);
        VX_VERIFY(ok);
    }

    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    static expected<basic_path, error> create(const S& s, const allocator_type& alloc = allocator_type())
    {
        basic_path result(alloc);
        const success ok = result.assign(s);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return result;
    }

    //=========================================================================
    // assignment
    //=========================================================================

    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    success assign(const S& s)
    {
        const arg<S> a(s);
        VX_RET_ERR_IF(!a, a.get_error());
        return replace_tail(0, T(), a.data(), a.size());
    }

    basic_path& operator=(string_type&& s) noexcept
    {
        m_string = vx::move(s);
        return *this;
    }

    template <typename S, VX_REQUIRES(is_source<S>::value)>
    basic_path& operator=(const S& s)
    {
        const auto ok = assign(s);
        VX_VERIFY(ok);
        return *this;
    }

    //=========================================================================
    // append and concat
    //=========================================================================

    // Adds a separator if it needs one. If s is absolute, or has another root name, it replaces this.
    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    success append(const S& s)
    {
        return append_to(size(), s);
    }

    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    basic_path& operator/=(const S& s)
    {
        const auto ok = append(s);
        VX_VERIFY(ok);
        return *this;
    }

    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    friend basic_path operator/(basic_path lhs, const S& rhs)
    {
        lhs /= rhs;
        return lhs;
    }

    // Only adds the text
    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    success concat(const S& s)
    {
        const arg<S> a(s);
        VX_RET_ERR_IF(!a, a.get_error());
        return replace_tail(size(), T(), a.data(), a.size());
    }

    success concat(T c)
    {
        return replace_tail(size(), T(), &c, 1);
    }

    basic_path& operator+=(T c)
    {
        const auto ok = concat(c);
        VX_VERIFY(ok);
        return *this;
    }

    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    basic_path& operator+=(const S& s)
    {
        const auto ok = concat(s);
        VX_VERIFY(ok);
        return *this;
    }

    //=========================================================================
    // modifiers
    //=========================================================================

    void clear() noexcept
    {
        m_string.clear();
    }

    success reserve(size_t new_capacity)
    {
        return m_string.reserve(new_capacity);
    }

    // Gives the string away. This is left empty.
    string_type release() noexcept
    {
        return vx::move(m_string);
    }

    basic_path& make_preferred() noexcept
    {
        os::path::make_preferred(m_string.data(), size());
        return *this;
    }

    // "a/b" -> "a/"
    basic_path& remove_filename() noexcept
    {
        return truncate(os::path::parse_filename(data(), size()).pos);
    }

    // "a/b.txt" -> "a/b"
    basic_path& remove_extension() noexcept
    {
        return truncate(os::path::parse_extension(data(), size()).pos);
    }

    // Removes the last element and the separators before it, but not the root: "a/b" -> "a"
    basic_path& pop_back() noexcept
    {
        return truncate(os::path::find_pop_back_end(data(), size()));
    }

    // Like remove_filename() and then append()
    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    success replace_filename(const S& s)
    {
        return append_to(os::path::parse_filename(data(), size()).pos, s);
    }

    // The dot in s is optional. If s is empty this only removes the extension.
    template <typename S, VX_REQUIRES(traits::is_string_arg<S>::value)>
    success replace_extension(const S& s)
    {
        const arg<S> a(s);
        VX_RET_ERR_IF(!a, a.get_error());
        const T dot = static_cast<T>(os::path::dot);
        const bool add_dot = a.size() != 0 && a.data()[0] != dot;
        return replace_tail(os::path::parse_extension(data(), size()).pos, add_dot ? dot : T(), a.data(), a.size());
    }

    // Removes ".", "x/.." and repeated separators, in place. Only looks at the text, so the result can
    // be another place if x is a symlink.
    basic_path& normalize() noexcept
    {
        return truncate(os::path::normalize(data(), size(), m_string.data()));
    }

    //=========================================================================
    // generation
    //=========================================================================

    // A copy after normalize()
    expected<basic_path, error> lexically_normal() const
    {
        auto result = create(*this, get_allocator());
        if (result)
        {
            result.value().normalize();
        }
        return result;
    }

    // How to get from base to this. Empty if there is no way. Only looks at the text.
    expected<basic_path, error> lexically_relative(basic_path_view<T> base) const
    {
        return make_relative(os::path::detail::analyze_relative(data(), size(), base.data(), base.size()));
    }

    // lexically_relative, or a copy of this if that is empty
    expected<basic_path, error> lexically_proximate(basic_path_view<T> base) const
    {
        const auto info = os::path::detail::analyze_relative(data(), size(), base.data(), base.size());
        return info.exists ? make_relative(info) : create(*this, get_allocator());
    }

    //=========================================================================
    // observers
    //=========================================================================

    operator basic_path_view<T>() const noexcept
    {
        return basic_path_view<T>(data(), size());
    }

    operator basic_cpath_view<T>() const noexcept
    {
        return basic_cpath_view<T>(data(), size());
    }

    const T* data() const noexcept
    {
        return m_string.data();
    }

    const T* c_str() const noexcept
    {
        return m_string.c_str();
    }

    size_t size() const noexcept
    {
        return m_string.size();
    }

    size_t capacity() const noexcept
    {
        return m_string.capacity();
    }

    const string_type& native() const noexcept
    {
        return m_string;
    }

    allocator_type get_allocator() const noexcept
    {
        return m_string.get_allocator();
    }

private:

    expected<basic_path, error> make_relative(os::path::detail::relative_info info) const
    {
        basic_path result(get_allocator());
        if (info.exists)
        {
            const size_t capacity = os::path::detail::max_relative_size(size(), info);
            VX_ASSUME(capacity != 0); // or GCC warns about writing to the empty string

            const success ok = result.m_string.grow_for_overwrite(capacity);
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
            result.truncate(os::path::detail::write_relative(data(), size(), info, result.m_string.data(), capacity));
        }
        return result;
    }

    basic_path& truncate(size_t new_size) noexcept
    {
        m_string.shrink(new_size);
        return *this;
    }

    // append, but to the first lhs_size characters
    template <typename S>
    success append_to(size_t lhs_size, const S& s)
    {
        const arg<S> a(s);
        VX_RET_ERR_IF(!a, a.get_error());

        const auto info = os::path::analyze_append(data(), lhs_size, a.data(), a.size());
        if (info.replace)
        {
            return replace_tail(0, T(), a.data(), a.size());
        }
        return replace_tail(info.lhs_size, info.add_separator ? basic_path::preferred_separator : T(), a.data() + info.rhs_start, a.size() - info.rhs_start);
    }

    // Replaces everything from pos with extra (unless it is null) and then s, which can be a part of
    // this path. Does not change anything if it fails.
    success replace_tail(size_t pos, T extra, const T* s, size_t count)
    {
        const size_t start = pos + (extra != T());
        VX_RET_ERR_IF(count > m_string.max_size() - start, err::size_error);

        const size_t old_size = size();
        const size_t new_size = start + count;

        if (new_size > old_size)
        {
            const bool is_own = data() <= s && s <= data() + old_size;
            const size_t off = is_own ? static_cast<size_t>(s - data()) : 0;

            const success ok = m_string.grow_for_overwrite(new_size);
            VX_RET_IF_UL(!ok, ok);

            s = is_own ? data() + off : s;
        }

        if (count != 0)
        {
            mem::move(m_string.data() + start, s, count * sizeof(T));
        }
        if (extra != T())
        {
            m_string[pos] = extra;
        }

        truncate(new_size);
        return success{};
    }

    string_type m_string;
};

using path = basic_path<>;

// Makes a path, such as from p.parent_path() / "file"
template <typename P, typename S, VX_REQUIRES(traits::is_path_view<P>::value&& traits::is_string_arg<S>::value)>
basic_path<typename P::value_type> operator/(const P& lhs, const S& rhs)
{
    basic_path<typename P::value_type> result(lhs);
    result /= rhs;
    return result;
}

} // namespace vx
