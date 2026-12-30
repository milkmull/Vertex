#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/container/_common/pointer_iterator.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/string/_common/string_common.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/string/search.hpp"
#include "vertex/core/string/string_view.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/type_identity.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace str {

template <typename T, typename Traits>
class basic_cstring_view
{
    static_assert((traits::is_char<T>::value), "T must be character type");

public:

    //=========================================================================
    // member types
    //=========================================================================

    using traits_type = Traits;
    using value_type = T;
    using pointer = const T*;
    using const_pointer = const T*;
    using reference = const T&;
    using const_reference = const T&;
    using size_type = str::size_type;
    using difference_type = ptrdiff_t;

    using iterator = vx::detail::pointer_iterator<basic_cstring_view, const value_type>;
    using const_iterator = vx::detail::pointer_iterator<basic_cstring_view, const value_type>;
    using reverse_iterator = vx::detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = vx::detail::reverse_pointer_iterator<const_iterator>;

    static constexpr size_type npos = str::npos;

    // Tag type used to opt in to unchecked construction from a pointer and a
    // size. The caller must guarantee that ptr[count] == T(). Prefer any of
    // the other constructors whenever possible; this one exists as an escape
    // hatch for buffers you know are null terminated but can't prove it
    // through the type system (e.g. a fixed-size C array you've null
    // terminated yourself).
    struct unsafe_t
    {};
    static constexpr unsafe_t unsafe{};

    //=========================================================================
    // constructors
    //=========================================================================

    constexpr basic_cstring_view() noexcept
        : m_view(str::empty_string<T>(), 0)
    {}

    constexpr basic_cstring_view(const basic_cstring_view&) noexcept = default;
    constexpr basic_cstring_view& operator=(const basic_cstring_view&) noexcept = default;

    // String literals are always null terminated, so this is always safe.
    template <size_type N>
    constexpr basic_cstring_view(const value_type (&str)[N]) noexcept
        : m_view(str, N - 1)
    {
        VX_ASSERT(str[N - 1] == T());
    }

    // Raw C strings are assumed to be null terminated, per convention.
    constexpr basic_cstring_view(const T* ptr) noexcept
        : m_view(ptr, traits_type::length(ptr))
    {}

    basic_cstring_view(nullptr_t) = delete;

    template <typename Allocator>
    constexpr basic_cstring_view(const str::basic_string<T, Traits, Allocator>& s) noexcept
        : m_view(s.c_str(), s.size())
    {}

    constexpr basic_cstring_view(unsafe_t, const T* ptr, const size_type count) noexcept
        : m_view(ptr, count)
    {
        VX_ASSERT(ptr);
        VX_ASSERT(ptr[count] == T());
    }

    //=========================================================================
    // element access
    //=========================================================================

    constexpr const_reference front() const noexcept
    {
        VX_ASSERT(!m_view.empty());
        return m_view[0];
    }

    constexpr const_reference back() const noexcept
    {
        VX_ASSERT(!m_view.empty());
        return m_view[m_view.size() - 1];
    }

    constexpr const_pointer data() const noexcept
    {
        return m_view.data();
    }

    constexpr const_pointer c_str() const noexcept
    {
        return m_view.data();
    }

    constexpr const_reference operator[](size_type i) const noexcept
    {
        VX_ASSERT(i < m_view.size());
        return m_view[i];
    }

    expected<const T&, err::code> at(size_type i) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= m_view.size(), err::out_of_range);
        return operator[](i);
    }

    //=========================================================================
    // iterators
    //=========================================================================

    const_iterator begin() const noexcept
    {
        return const_iterator(m_view.data());
    }
    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    const_iterator end() const noexcept
    {
        return const_iterator(m_view.data() + m_view.size());
    }
    const_iterator cend() const noexcept
    {
        return end();
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }
    const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }
    const_reverse_iterator crend() const noexcept
    {
        return rend();
    }

    //=========================================================================
    // size
    //=========================================================================

    constexpr bool empty() const noexcept
    {
        return m_view.empty();
    }
    constexpr size_type size() const noexcept
    {
        return m_view.size();
    }
    constexpr size_type length() const noexcept
    {
        return size();
    }
    constexpr size_type data_size() const noexcept
    {
        return size() * sizeof(value_type);
    }
    static constexpr size_type max_size() noexcept
    {
        return mem::max_array_size<T>();
    }

    //=========================================================================
    // memory
    //=========================================================================

    constexpr void swap(basic_cstring_view& other) noexcept
    {
        const basic_string_view<T, Traits> tmp{ m_view };
        m_view = other.m_view;
        other.m_view = tmp;
    }

    //=========================================================================
    // prefix removal
    //=========================================================================

    constexpr void remove_prefix(const size_type count) noexcept
    {
        VX_ASSERT(m_view.size() >= count);
        m_view.remove_prefix(count);
    }

    //=========================================================================
    // string ops
    //=========================================================================

    constexpr size_type copy(T* const ptr, const size_type count, const size_type off = 0) const
    {
        return view(off).copy(ptr, count);
    }

    constexpr basic_cstring_view substr(const size_type off = 0) const
    {
        VX_ASSERT(off <= m_view.size());
        return basic_cstring_view(unsafe, m_view.data() + off, m_view.size() - off);
    }

    constexpr basic_string_view<T, Traits> view(const size_type off = 0, const size_type count = npos) const noexcept
    {
        return m_view.substr(off, count);
    }

    //=========================================================================
    // compare
    //=========================================================================

    constexpr int compare(const basic_string_view<T, Traits> right) const noexcept
    {
        return m_view.compare(right);
    }

    constexpr int compare(const T* const ptr) const noexcept
    {
        return m_view.compare(basic_string_view<T, Traits>(ptr));
    }

    //=========================================================================
    // find
    //=========================================================================

    constexpr size_type find(const basic_string_view<T, Traits> right, const size_type off = 0) const noexcept
    {
        return m_view.find(right, off);
    }

    constexpr size_type find(const T c, const size_type off = 0) const noexcept
    {
        return m_view.find(c, off);
    }

    constexpr size_type rfind(const basic_string_view<T, Traits> right, const size_type off = npos) const noexcept
    {
        return m_view.rfind(right, off);
    }

    constexpr size_type rfind(const T c, const size_type off = npos) const noexcept
    {
        return m_view.rfind(c, off);
    }

    constexpr size_type find_first_of(const basic_string_view<T, Traits> right, const size_type off = 0) const noexcept
    {
        return m_view.find_first_of(right, off);
    }

    constexpr size_type find_last_of(const basic_string_view<T, Traits> right, const size_type off = npos) const noexcept
    {
        return m_view.find_last_of(right, off);
    }

    constexpr size_type find_first_not_of(const basic_string_view<T, Traits> right, const size_type off = 0) const noexcept
    {
        return m_view.find_first_not_of(right, off);
    }

    constexpr size_type find_last_not_of(const basic_string_view<T, Traits> right, const size_type off = npos) const noexcept
    {
        return m_view.find_last_not_of(right, off);
    }

private:

    basic_string_view<T, Traits> m_view;
};

//=========================================================================
// comparison operators
//=========================================================================

template <typename T, typename Traits>
constexpr bool operator==(
    const basic_cstring_view<T, Traits> lhs,
    const basic_cstring_view<T, Traits> rhs) noexcept
{
    using traits_type = typename basic_cstring_view<T, Traits>::traits_type;
    return detail::equal<traits_type>(lhs.data(), lhs.size(), rhs.data(), rhs.size());
}

template <typename T, typename Traits, int = 1>
constexpr bool operator==(
    const basic_cstring_view<T, Traits> lhs,
    const typename traits::type_identity<basic_cstring_view<T, Traits>>::type rhs) noexcept
{
    using traits_type = typename basic_cstring_view<T, Traits>::traits_type;
    return detail::equal<traits_type>(lhs.data(), lhs.size(), rhs.data(), rhs.size());
}

template <typename T, typename Traits, int = 2>
constexpr bool operator==(
    const typename traits::type_identity<basic_cstring_view<T, Traits>>::type lhs,
    const basic_cstring_view<T, Traits> rhs) noexcept
{
    using traits_type = typename basic_cstring_view<T, Traits>::traits_type;
    return detail::equal<traits_type>(lhs.data(), lhs.size(), rhs.data(), rhs.size());
}

//=========================================================================

template <typename T, typename Traits>
constexpr bool operator!=(
    basic_cstring_view<T, Traits> lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return !(lhs == rhs);
}

template <typename T, typename Traits, int = 1>
constexpr bool operator!=(
    basic_cstring_view<T, Traits> lhs,
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type rhs) noexcept
{
    return !(lhs == rhs);
}

template <typename T, typename Traits, int = 2>
constexpr bool operator!=(
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return !(lhs == rhs);
}

//=========================================================================


template <typename T, typename Traits>
constexpr bool operator<(
    basic_cstring_view<T, Traits> lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

template <typename T, typename Traits, int = 1>
constexpr bool operator<(
    basic_cstring_view<T, Traits> lhs,
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

template <typename T, typename Traits, int = 2>
constexpr bool operator<(
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

//=========================================================================

template <typename T, typename Traits>
constexpr bool operator>(
    basic_cstring_view<T, Traits> lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return rhs < lhs;
}

template <typename T, typename Traits, int = 1>
constexpr bool operator>(
    basic_cstring_view<T, Traits> lhs,
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type rhs) noexcept
{
    return rhs < lhs;
}

template <typename T, typename Traits, int = 2>
constexpr bool operator>(
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return rhs < lhs;
}

//=========================================================================

template <typename T, typename Traits>
constexpr bool operator<=(
    basic_cstring_view<T, Traits> lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return !(rhs < lhs);
}

template <typename T, typename Traits, int = 1>
constexpr bool operator<=(
    basic_cstring_view<T, Traits> lhs,
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type rhs) noexcept
{
    return !(rhs < lhs);
}

template <typename T, typename Traits, int = 2>
constexpr bool operator<=(
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return !(rhs < lhs);
}

//=========================================================================

template <typename T, typename Traits>
constexpr bool operator>=(
    basic_cstring_view<T, Traits> lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return !(lhs < rhs);
}

template <typename T, typename Traits, int = 1>
constexpr bool operator>=(
    basic_cstring_view<T, Traits> lhs,
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type rhs) noexcept
{
    return !(lhs < rhs);
}

template <typename T, typename Traits, int = 2>
constexpr bool operator>=(
    typename traits::type_identity<basic_cstring_view<T, Traits>>::type lhs,
    basic_cstring_view<T, Traits> rhs) noexcept
{
    return !(lhs < rhs);
}

} // namespace str

//=========================================================================

using cstring_view = str::basic_cstring_view<char>;
using wcstring_view = str::basic_cstring_view<wchar_t>;
#if VX_HAVE_STD_CHAR8_T
using u8cstring_view = str::basic_cstring_view<char8_t>;
#endif // VX_HAVE_STD_CHAR8_T
using u16cstring_view = str::basic_cstring_view<char16_t>;
using u32cstring_view = str::basic_cstring_view<char32_t>;

} // namespace vx
