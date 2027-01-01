#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/container/_common/pointer_iterator.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/functional/hash.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/char_ranges.hpp"
#include "vertex/core/string/_common/str_bounds.hpp"
#include "vertex/core/string/_common/str_common.hpp"
#include "vertex/core/string/_common/str_operators.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/string/search.hpp"
#include "vertex/core/string/string_compare.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_convertible.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/traits/type_identity.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace str {

template <typename T>
class basic_string_view
{
    static_assert((traits::is_char<T>::value), "T must be character type");

    template <typename S>
    struct is_compatible_string : traits::is_string_of<S, T>
    {};

public:

    //=========================================================================
    // member types
    //=========================================================================

    using value_type = T;
    using pointer = const T*;
    using const_pointer = const T*;
    using reference = const T&;
    using const_reference = const T&;
    using size_type = str::size_type;
    using difference_type = ptrdiff_t;

    using iterator = vx::detail::pointer_iterator<basic_string_view, const value_type>;
    using const_iterator = vx::detail::pointer_iterator<basic_string_view, const value_type>;
    using reverse_iterator = vx::detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = vx::detail::reverse_pointer_iterator<const_iterator>;

    static constexpr size_type npos = str::npos;

    //=========================================================================
    // constructors
    //=========================================================================

    constexpr basic_string_view() noexcept
        : m_data(), m_size(0)
    {}

    constexpr basic_string_view(const basic_string_view&) noexcept = default;
    constexpr basic_string_view& operator=(const basic_string_view&) noexcept = default;

    // Also for arrays. One that takes the size of the array would be wrong for a buffer.
    constexpr basic_string_view(const T* ptr) noexcept
        : m_data(ptr), m_size(str::length(ptr))
    {}

    basic_string_view(decltype(nullptr)) = delete;

    constexpr basic_string_view(const T* ptr, const size_type count) noexcept
        : m_data(ptr), m_size(count)
    {
        VX_ASSERT(count == 0 || ptr);
    }

    //=========================================================================
    // assign
    //=========================================================================

    constexpr basic_string_view& assign(const basic_string_view other) noexcept
    {
        return *this = other;
    }

    //=========================================================================

    constexpr basic_string_view& assign(const basic_string_view other, const size_type off, const size_type count = npos)
    {
        return *this = other.substr(off, count);
    }

    //=========================================================================

    constexpr basic_string_view& assign(const T* ptr)
    {
        return *this = basic_string_view(ptr);
    }

    constexpr basic_string_view& assign(const T* ptr, const size_type count) noexcept
    {
        VX_ASSERT(count == 0 || ptr);
        m_data = ptr;
        m_size = count;
        return *this;
    }

    //=========================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    constexpr basic_string_view& assign(const S& t) noexcept
    {
        m_data = t.data();
        m_size = static_cast<size_type>(t.size());
        return *this;
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    constexpr basic_string_view& assign(const S& t, const size_type off, const size_type count = npos)
    {
        return *this = basic_string_view(t.data(), static_cast<size_type>(t.size())).substr(off, count);
    }

    //=========================================================================
    // element access
    //=========================================================================

    constexpr const_reference front() const noexcept
    {
        VX_ASSERT(m_size > 0);
        return m_data[0];
    }

    constexpr const_reference back() const noexcept
    {
        VX_ASSERT(m_size > 0);
        return m_data[m_size - 1];
    }

    constexpr const_pointer data() const noexcept
    {
        return m_data;
    }

    constexpr const_reference operator[](size_type i) const noexcept
    {
        VX_ASSERT(i < m_size);
        return m_data[i];
    }

    expected<const T&, error> at(size_type i) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= size(), err::out_of_range);
        return operator[](i);
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() noexcept
    {
        return iterator(m_data);
    }

    const_iterator begin() const noexcept
    {
        return const_iterator(m_data);
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    iterator end() noexcept
    {
        return iterator(m_data + m_size);
    }

    const_iterator end() const noexcept
    {
        return const_iterator(m_data + m_size);
    }

    const_iterator cend() const noexcept
    {
        return end();
    }

    reverse_iterator rbegin() noexcept
    {
        return reverse_iterator(end());
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    const_reverse_iterator crbegin() const noexcept
    {
        return rbegin();
    }

    reverse_iterator rend() noexcept
    {
        return reverse_iterator(begin());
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
        return m_size == 0;
    }

    constexpr bool full() const noexcept
    {
        return m_size == max_size();
    }

    constexpr size_type size() const noexcept
    {
        return m_size;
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

    constexpr void swap(basic_string_view& other) noexcept
    {
        const basic_string_view tmp{ other };
        other = *this;
        *this = tmp;
    }

    //=========================================================================
    // prefix/suffix
    //=========================================================================

    constexpr void remove_prefix(const size_type count) noexcept
    {
        VX_ASSERT(m_size >= count);
        m_data += count;
        m_size -= count;
    }

    constexpr void remove_suffix(const size_type count) noexcept
    {
        VX_ASSERT(m_size >= count);
        m_size -= count;
    }

    //=========================================================================
    // string ops
    //=========================================================================

public:

    constexpr size_type copy(T* const ptr, size_type count, const size_type off = 0) const
    {
        if (!detail::check_offset(m_size, off))
        {
            return 0;
        }

        count = detail::clamp_suffix_size(m_size, off, count);
        detail::copy_chars(ptr, m_data + off, count);
        return count;
    }

    constexpr basic_string_view substr(const size_type off = 0, size_type count = npos) const
    {
        if (!detail::check_offset(m_size, off))
        {
            return basic_string_view();
        }

        count = detail::clamp_suffix_size(m_size, off, count);
        return basic_string_view(m_data + off, count);
    }

    constexpr basic_string_view view(const size_type off = 0, size_type count = npos) const noexcept
    {
        return substr(off, count);
    }

    //=========================================================================
    // compare
    //=========================================================================

    constexpr int compare(const basic_string_view right) const noexcept
    {
        return str::compare(m_data, m_size, right.m_data, right.m_size);
    }

    constexpr int compare(const size_type off, const size_type nx, const basic_string_view right) const
    {
        return substr(off, nx).compare(right);
    }

    constexpr int compare(const size_type off, const size_type nx, const basic_string_view right, const size_type roff, const size_type count) const
    {
        return substr(off, nx).compare(right.substr(roff, count));
    }

    constexpr int compare(const T* const ptr) const noexcept
    {
        return compare(basic_string_view(ptr));
    }

    constexpr int compare(const size_type off, const size_type nx, const T* const ptr) const
    {
        return substr(off, nx).compare(basic_string_view(ptr));
    }

    constexpr int compare(const size_type off, const size_type nx, const T* const ptr, const size_type count) const
    {
        return substr(off, nx).compare(basic_string_view(ptr, count));
    }

    //=========================================================================
    // find
    //=========================================================================

    constexpr size_type find(const basic_string_view right, const size_type off = 0) const noexcept
    {
        return str::find(m_data, m_size, right.m_data, right.m_size, off);
    }

    constexpr size_type find(const T c, const size_type off = 0) const noexcept
    {
        return str::find(m_data, m_size, c, off);
    }

    constexpr size_type find(const T* const ptr, const size_type off, const size_type count) const noexcept
    {
        return str::find(m_data, m_size, ptr, count, off);
    }

    constexpr size_type find(const T* const ptr, const size_type off = 0) const noexcept
    {
        return str::find(m_data, m_size, ptr, str::length(ptr), off);
    }

    constexpr size_type rfind(const basic_string_view right, const size_type off = npos) const noexcept
    {
        return str::rfind(m_data, m_size, right.m_data, right.m_size, off);
    }

    constexpr size_type rfind(const T c, const size_type off = npos) const noexcept
    {
        return str::rfind(m_data, m_size, c, off);
    }

    constexpr size_type rfind(const T* const ptr, const size_type off, const size_type count) const noexcept
    {
        return str::rfind(m_data, m_size, ptr, count, off);
    }

    constexpr size_type rfind(const T* const ptr, const size_type off = npos) const noexcept
    {
        return str::rfind(m_data, m_size, ptr, str::length(ptr), off);
    }

    constexpr size_type find_first_of(const basic_string_view right, const size_type off = 0) const noexcept
    {
        return str::find_first_of(m_data, m_size, right.m_data, right.m_size, off);
    }

    constexpr size_type find_first_of(const T c, const size_type off = 0) const noexcept
    {
        return str::find(m_data, m_size, c, off);
    }

    constexpr size_type find_first_of(const T* const ptr, const size_type off, const size_type count) const noexcept
    {
        return str::find_first_of(m_data, m_size, ptr, count, off);
    }

    constexpr size_type find_first_of(const T* const ptr, const size_type off = 0) const noexcept
    {
        return str::find_first_of(m_data, m_size, ptr, str::length(ptr), off);
    }

    constexpr size_type find_last_of(const basic_string_view right, const size_type off = npos) const noexcept
    {
        return str::find_last_of(m_data, m_size, right.m_data, right.m_size, off);
    }

    constexpr size_type find_last_of(const T c, const size_type off = npos) const noexcept
    {
        return str::rfind(m_data, m_size, c, off);
    }

    constexpr size_type find_last_of(const T* const ptr, const size_type off, const size_type count) const noexcept
    {
        return str::find_last_of(m_data, m_size, ptr, count, off);
    }

    constexpr size_type find_last_of(const T* const ptr, const size_type off = npos) const noexcept
    {
        return str::find_last_of(m_data, m_size, ptr, str::length(ptr), off);
    }

    constexpr size_type find_first_not_of(const basic_string_view right, const size_type off = 0) const noexcept
    {
        return str::find_first_not_of(m_data, m_size, right.m_data, right.m_size, off);
    }

    constexpr size_type find_first_not_of(const T c, const size_type off = 0) const noexcept
    {
        return str::find_first_not_of(m_data, m_size, c, off);
    }

    constexpr size_type find_first_not_of(const T* const ptr, const size_type off, const size_type count) const noexcept
    {
        return str::find_first_not_of(m_data, m_size, ptr, count, off);
    }

    constexpr size_type find_first_not_of(const T* const ptr, const size_type off = 0) const noexcept
    {
        return str::find_first_not_of(m_data, m_size, ptr, str::length(ptr), off);
    }

    constexpr size_type find_last_not_of(const basic_string_view right, const size_type off = npos) const noexcept
    {
        return str::find_last_not_of(m_data, m_size, right.m_data, right.m_size, off);
    }

    constexpr size_type find_last_not_of(const T c, const size_type off = npos) const noexcept
    {
        return str::find_last_not_of(m_data, m_size, c, off);
    }

    constexpr size_type find_last_not_of(const T* const ptr, const size_type off, const size_type count) const noexcept
    {
        return str::find_last_not_of(m_data, m_size, ptr, count, off);
    }

    constexpr size_type find_last_not_of(const T* const ptr, const size_type off = npos) const noexcept
    {
        return str::find_last_not_of(m_data, m_size, ptr, str::length(ptr), off);
    }

private:

    const_pointer m_data;
    size_type m_size;
};

//=========================================================================
// comparison operators
//=========================================================================

template <typename T>
constexpr bool operator==(
    const basic_string_view<T> lhs,
    const basic_string_view<T> rhs) noexcept
{
    return str::equal(lhs.data(), lhs.size(), rhs.data(), rhs.size());
}

template <typename T, int = 1>
constexpr bool operator==(
    const basic_string_view<T> lhs,
    const typename traits::type_identity<basic_string_view<T>>::type rhs) noexcept
{
    return str::equal(lhs.data(), lhs.size(), rhs.data(), rhs.size());
}

template <typename T, int = 2>
constexpr bool operator==(
    const typename traits::type_identity<basic_string_view<T>>::type lhs,
    const basic_string_view<T> rhs) noexcept
{
    return str::equal(lhs.data(), lhs.size(), rhs.data(), rhs.size());
}

//=========================================================================

template <typename T>
constexpr bool operator!=(
    basic_string_view<T> lhs,
    basic_string_view<T> rhs) noexcept
{
    return !(lhs == rhs);
}

template <typename T, int = 1>
constexpr bool operator!=(
    basic_string_view<T> lhs,
    typename traits::type_identity<basic_string_view<T>>::type rhs) noexcept
{
    return !(lhs == rhs);
}

template <typename T, int = 2>
constexpr bool operator!=(
    typename traits::type_identity<basic_string_view<T>>::type lhs,
    basic_string_view<T> rhs) noexcept
{
    return !(lhs == rhs);
}

//=========================================================================


template <typename T>
constexpr bool operator<(
    basic_string_view<T> lhs,
    basic_string_view<T> rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

template <typename T, int = 1>
constexpr bool operator<(
    basic_string_view<T> lhs,
    typename traits::type_identity<basic_string_view<T>>::type rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

template <typename T, int = 2>
constexpr bool operator<(
    typename traits::type_identity<basic_string_view<T>>::type lhs,
    basic_string_view<T> rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

//=========================================================================

template <typename T>
constexpr bool operator>(
    basic_string_view<T> lhs,
    basic_string_view<T> rhs) noexcept
{
    return rhs < lhs;
}

template <typename T, int = 1>
constexpr bool operator>(
    basic_string_view<T> lhs,
    typename traits::type_identity<basic_string_view<T>>::type rhs) noexcept
{
    return rhs < lhs;
}

template <typename T, int = 2>
constexpr bool operator>(
    typename traits::type_identity<basic_string_view<T>>::type lhs,
    basic_string_view<T> rhs) noexcept
{
    return rhs < lhs;
}

//=========================================================================

template <typename T>
constexpr bool operator<=(
    basic_string_view<T> lhs,
    basic_string_view<T> rhs) noexcept
{
    return !(rhs < lhs);
}

template <typename T, int = 1>
constexpr bool operator<=(
    basic_string_view<T> lhs,
    typename traits::type_identity<basic_string_view<T>>::type rhs) noexcept
{
    return !(rhs < lhs);
}

template <typename T, int = 2>
constexpr bool operator<=(
    typename traits::type_identity<basic_string_view<T>>::type lhs,
    basic_string_view<T> rhs) noexcept
{
    return !(rhs < lhs);
}

//=========================================================================

template <typename T>
constexpr bool operator>=(
    basic_string_view<T> lhs,
    basic_string_view<T> rhs) noexcept
{
    return !(lhs < rhs);
}

template <typename T, int = 1>
constexpr bool operator>=(
    basic_string_view<T> lhs,
    typename traits::type_identity<basic_string_view<T>>::type rhs) noexcept
{
    return !(lhs < rhs);
}

template <typename T, int = 2>
constexpr bool operator>=(
    typename traits::type_identity<basic_string_view<T>>::type lhs,
    basic_string_view<T> rhs) noexcept
{
    return !(lhs < rhs);
}

//=========================================================================
// hashing
//=========================================================================

// compares anything that converts to a view
template <typename T>
struct string_equal
{
    using is_transparent = void;

    constexpr bool operator()(const basic_string_view<T> a, const basic_string_view<T> b) const noexcept
    {
        return str::equal(a.data(), a.size(), b.data(), b.size());
    }
};

// The same text has the same hash in every string type. A hash table with this hasher can
// search for anything that converts to a view, without making a string of it.
template <typename T>
struct string_hash
{
    using is_avalanching = void;
    using is_transparent = void;
    using lookup_type = basic_string_view<T>; // what tables turn the key of a lookup into
    using default_eq = string_equal<T>;       // what tables use if no eq is given

    hash_t operator()(const basic_string_view<T> s) const noexcept
    {
        return hashing::hash_bytes(s.data(), s.size() * sizeof(T));
    }
};

namespace detail {

template <typename S, bool = traits::is_string_like<S>::value>
struct is_hashable_string : traits::false_type
{};

template <typename S>
struct is_hashable_string<S, true> : traits::is_convertible<const S&, basic_string_view<typename S::value_type>>
{};

} // namespace detail
} // namespace str

//=========================================================================

using string_view = str::basic_string_view<char>;
using wstring_view = str::basic_string_view<wchar_t>;
#if VX_HAVE_STD_CHAR8_T
using u8string_view = str::basic_string_view<char8_t>;
#endif // VX_HAVE_STD_CHAR8_T
using u16string_view = str::basic_string_view<char16_t>;
using u32string_view = str::basic_string_view<char32_t>;

// every string type
template <typename S>
struct hash<S, VX_TRAITS_REQUIRES_TYPE(str::detail::is_hashable_string<S>::value)> : str::string_hash<typename S::value_type>
{};

} // namespace vx
