#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/error/verify.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/string/_common/str_common.hpp"
#include "vertex/base/string/cstring.hpp"
#include "vertex/base/traits/is_character.hpp"
#include "vertex/std/container/_common/pointer_iterator.hpp"
#include "vertex/std/container/_common/static_array_base.hpp"
#include "vertex/std/initializer_list.hpp"
#include "vertex/std/iterator.hpp"
#include "vertex/std/memory/to_address.hpp"
#include "vertex/std/string/_common/char_ranges.hpp"
#include "vertex/std/string/_common/str_operators.hpp"
#include "vertex/std/string/cstring_view.hpp"
#include "vertex/std/string/string_view.hpp"
#include "vertex/std/traits/iterator_traits.hpp"
#include "vertex/std/traits/string_traits.hpp"

namespace vx {
namespace str {
namespace detail {

//=========================================================================
// splice
//
// Every edit is "replace [off, off + removed) with count characters". These
// depend only on the character type, so every capacity shares them. p holds
// size characters and a terminator. The caller has already checked the range
// and that the result fits.
//=========================================================================

// src may point into p.
template <typename T>
VX_NO_INLINE void static_splice(T* p, size_t size, size_t off, size_t removed, const T* src, size_t count) noexcept
{
    const size_t old_tail = off + removed;
    const size_t new_tail = off + count;
    const size_t tail_count = size - old_tail + 1; // with the terminator

    if (count <= removed)
    {
        // the source is read before the tail moves over it
        move_chars(p + off, src, count);
        move_chars(p + new_tail, p + old_tail, tail_count);
        return;
    }

    const uintptr_t first = reinterpret_cast<uintptr_t>(p);
    const uintptr_t from = reinterpret_cast<uintptr_t>(src);
    const bool aliased = from >= first && from <= first + size * sizeof(T);

    move_chars(p + new_tail, p + old_tail, tail_count);

    if (!aliased)
    {
        copy_chars(p + off, src, count);
        return;
    }

    // characters before old_tail are still in place, the rest moved with the tail
    const size_t si = static_cast<size_t>(src - p);
    const size_t unmoved = si < old_tail ? (count < old_tail - si ? count : old_tail - si) : 0;

    move_chars(p + off, src, unmoved);
    move_chars(p + off + unmoved, src + unmoved + (count - removed), count - unmoved);
}

template <typename T>
VX_NO_INLINE void static_splice_fill(T* p, size_t size, size_t off, size_t removed, size_t count, T c) noexcept
{
    move_chars(p + off + count, p + off + removed, size - off - removed + 1);
    fill_chars(p + off, count, c);
}

} // namespace detail

//=========================================================================
// basic_static_string
//=========================================================================

// A string with room for exactly N characters (plus the terminator) stored
// inside the object. It never allocates, and it is trivially copyable. Sources
// may point into the string itself.
template <typename T, size_t N>
class basic_static_string
{
    static_assert(traits::is_character<T>::value, "T must be character type");
    static_assert(N > 0, "N must not be 0");

    using stored_size_type = vx::detail::static_size_t<N>;

    template <typename U, size_t M>
    friend class basic_static_string;

    // other string types with the same character type
    template <typename S>
    static constexpr bool is_compatible_string =
        traits::is_string_like<S>::value && traits::is_string_of<S, T>::value;

public:

    //=========================================================================
    // member types
    //=========================================================================

    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = str::size_type;
    using difference_type = ptrdiff_t;
    using view_type = basic_string_view<T>;

    using iterator = vx::detail::pointer_iterator<basic_static_string, T>;
    using const_iterator = vx::detail::pointer_iterator<basic_static_string, const T>;
    using reverse_iterator = vx::detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = vx::detail::reverse_pointer_iterator<const_iterator>;

    static constexpr size_type npos = str::npos;

private:

    stored_size_type m_size = 0;
    T m_chars[N + 1]; // only [0, size()] is initialized

    void set_size(size_type n) noexcept
    {
        m_size = static_cast<stored_size_type>(n);
    }

    // Appending moves nothing, so it skips the splice. src may point into this
    // string.
    success append_chars(const T* src, size_type count) noexcept
    {
        VX_RET_ERR_IF(count > N - size(), err::size_error);
        detail::move_chars(m_chars + size(), src, count);
        set_size(size() + count);
        m_chars[size()] = T();
        return success{};
    }

    //=========================================================================
    // the two edits everything else is built on
    //=========================================================================

    success splice(size_type off, size_type removed, const T* src, size_type count) noexcept
    {
        VX_RET_ERR_IF(off > size(), err::out_of_range);
        removed = removed < size() - off ? removed : size() - off;
        VX_RET_ERR_IF(count > N - (size() - removed), err::size_error);

        detail::static_splice(m_chars, size(), off, removed, src, count);
        set_size(size() - removed + count);
        return success{};
    }

    success splice_fill(size_type off, size_type removed, size_type count, T c) noexcept
    {
        VX_RET_ERR_IF(off > size(), err::out_of_range);
        removed = removed < size() - off ? removed : size() - off;
        VX_RET_ERR_IF(count > N - (size() - removed), err::size_error);

        detail::static_splice_fill(m_chars, size(), off, removed, count, c);
        set_size(size() - removed + count);
        return success{};
    }

    template <typename IT>
    success splice_range(size_type off, size_type removed, IT first, IT last) noexcept
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

        if constexpr (traits::is_contiguous_iterator_of<IT, T>::value)
        {
            return splice(off, removed, mem::to_address(first), static_cast<size_type>(vx::distance(first, last)));
        }
        else
        {
            // collect the characters first, in case they come from this string
            basic_static_string tmp;
            for (; first != last; ++first)
            {
                const auto ok = tmp.push_back(*first);
                VX_RET_ERR_IF(!ok, ok);
            }
            return splice(off, removed, tmp.data(), tmp.size());
        }
    }

    // the part of s starting at off, at most count long
    template <typename S>
    static view_type part(const S& s, size_type off, size_type count) noexcept
    {
        return view_type(s.data(), static_cast<size_type>(s.size())).view(off, count);
    }

    expected<iterator, error> at_offset(const success ok, size_type off) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return iterator(m_chars + off);
    }

    iterator verified(const success ok, size_type off) noexcept
    {
        VX_VERIFY(ok);
        return iterator(m_chars + off);
    }

    size_type offset_of(const_iterator pos) const noexcept
    {
        return static_cast<size_type>(pos.ptr() - m_chars);
    }

    static size_type length_of(const T* s) noexcept
    {
        return static_cast<size_type>(str::length(s));
    }

public:

    //=========================================================================
    // constructors
    //
    // These are fatal if the characters don't fit. Use create() to check.
    //=========================================================================

    basic_static_string() noexcept
    {
        m_chars[0] = T();
    }

    basic_static_string(decltype(nullptr)) = delete;

    basic_static_string(const T* s) noexcept
        : basic_static_string()
    {
        const auto ok = assign(s);
        VX_VERIFY(ok);
    }

    basic_static_string(const T* s, size_type count) noexcept
        : basic_static_string()
    {
        const auto ok = assign(s, count);
        VX_VERIFY(ok);
    }

    basic_static_string(size_type count, T c) noexcept
        : basic_static_string()
    {
        const auto ok = assign(count, c);
        VX_VERIFY(ok);
    }

    basic_static_string(std::initializer_list<T> init) noexcept
        : basic_static_string()
    {
        const auto ok = assign(init);
        VX_VERIFY(ok);
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    basic_static_string(IT first, IT last) noexcept
        : basic_static_string()
    {
        const auto ok = assign(first, last);
        VX_VERIFY(ok);
    }

    // from a smaller one, which always fits
    template <size_t M, VX_REQUIRES((M < N))>
    basic_static_string(const basic_static_string<T, M>& other) noexcept
    {
        detail::copy_chars(m_chars, other.data(), other.size() + 1);
        set_size(other.size());
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    explicit basic_static_string(const S& other) noexcept
        : basic_static_string()
    {
        const auto ok = assign(other);
        VX_VERIFY(ok);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    basic_static_string(const S& other, size_type off, size_type count = npos) noexcept
        : basic_static_string()
    {
        const auto ok = assign(other, off, count);
        VX_VERIFY(ok);
    }

    //=========================================================================
    // fallible construction
    //=========================================================================

    template <typename... Args>
    static expected<basic_static_string, error> create(Args&&... args) noexcept
    {
        basic_static_string s;

        if constexpr (sizeof...(Args) != 0)
        {
            const auto ok = s.assign(vx::forward<Args>(args)...);
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        }

        return s;
    }

    //=========================================================================
    // assign
    //=========================================================================

    basic_static_string& operator=(T c) noexcept
    {
        const auto ok = assign(c);
        VX_VERIFY(ok);
        return *this;
    }

    basic_static_string& operator=(const T* s) noexcept
    {
        const auto ok = assign(s);
        VX_VERIFY(ok);
        return *this;
    }

    basic_static_string& operator=(std::initializer_list<T> init) noexcept
    {
        const auto ok = assign(init);
        VX_VERIFY(ok);
        return *this;
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    basic_static_string& operator=(const S& other) noexcept
    {
        const auto ok = assign(other);
        VX_VERIFY(ok);
        return *this;
    }

    success assign(T c) noexcept
    {
        return splice_fill(0, npos, 1, c);
    }
    success assign(size_type count, T c) noexcept
    {
        return splice_fill(0, npos, count, c);
    }
    success assign(const T* s) noexcept
    {
        return splice(0, npos, s, length_of(s));
    }
    success assign(const T* s, size_type count) noexcept
    {
        return splice(0, npos, s, count);
    }
    success assign(std::initializer_list<T> init) noexcept
    {
        return splice(0, npos, init.begin(), init.size());
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success assign(IT first, IT last) noexcept
    {
        return splice_range(0, npos, first, last);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    success assign(const S& other) noexcept
    {
        return splice(0, npos, other.data(), static_cast<size_type>(other.size()));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    success assign(const S& other, size_type off, size_type count = npos) noexcept
    {
        VX_RET_ERR_IF(off > static_cast<size_type>(other.size()), err::out_of_range);
        const view_type v = part(other, off, count);
        return splice(0, npos, v.data(), v.size());
    }

    //=========================================================================
    // conversion
    //=========================================================================

    operator basic_string_view<T>() const noexcept
    {
        return basic_string_view<T>(m_chars, size());
    }

    operator basic_cstring_view<T>() const noexcept
    {
        return basic_cstring_view<T>(*this);
    }

    //=========================================================================
    // element access
    //=========================================================================

    reference front() noexcept
    {
        VX_ASSERT(!empty());
        return m_chars[0];
    }

    const_reference front() const noexcept
    {
        VX_ASSERT(!empty());
        return m_chars[0];
    }

    reference back() noexcept
    {
        VX_ASSERT(!empty());
        return m_chars[size() - 1];
    }

    const_reference back() const noexcept
    {
        VX_ASSERT(!empty());
        return m_chars[size() - 1];
    }

    pointer data() noexcept
    {
        return m_chars;
    }
    const_pointer data() const noexcept
    {
        return m_chars;
    }
    const_pointer c_str() const noexcept
    {
        return m_chars;
    }

    reference operator[](size_type i) noexcept
    {
        VX_ASSERT(i <= size());
        return m_chars[i];
    }

    const_reference operator[](size_type i) const noexcept
    {
        VX_ASSERT(i <= size());
        return m_chars[i];
    }

    expected<reference, error> at(size_type i) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= size(), err::out_of_range);
        return m_chars[i];
    }

    expected<const_reference, error> at(size_type i) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= size(), err::out_of_range);
        return m_chars[i];
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() noexcept
    {
        return iterator(m_chars);
    }
    const_iterator begin() const noexcept
    {
        return const_iterator(m_chars);
    }
    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    iterator end() noexcept
    {
        return iterator(m_chars + size());
    }
    const_iterator end() const noexcept
    {
        return const_iterator(m_chars + size());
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
    // size and capacity
    //=========================================================================

    bool empty() const noexcept
    {
        return m_size == 0;
    }
    bool full() const noexcept
    {
        return size() == N;
    }
    size_type size() const noexcept
    {
        return m_size;
    }
    size_type length() const noexcept
    {
        return m_size;
    }
    size_type size_bytes() const noexcept
    {
        return size() * sizeof(T);
    }
    static constexpr size_type capacity() noexcept
    {
        return N;
    }
    static constexpr size_type max_size() noexcept
    {
        return N;
    }

    // reserve and shrink_to_fit exist so generic code can use either string
    success reserve(size_type new_capacity) const noexcept
    {
        VX_RET_ERR_IF(new_capacity > N, err::size_error);
        return success{};
    }

    success shrink_to_fit() const noexcept
    {
        return success{};
    }

    void clear() noexcept
    {
        m_size = 0;
        m_chars[0] = T();
    }

    success resize(size_type new_size, T c = T()) noexcept
    {
        VX_RET_ERR_IF(new_size > N, err::size_error);

        if (new_size > size())
        {
            detail::fill_chars(m_chars + size(), new_size - size(), c);
        }

        set_size(new_size);
        m_chars[new_size] = T();
        return success{};
    }

    // Makes it longer, but leaves the new characters unspecified instead of filling them. For when all
    // of them are written next. new_size must not be less than size().
    success grow_for_overwrite(size_type new_size) noexcept
    {
        VX_ASSERT(new_size >= size());
        VX_RET_ERR_IF(new_size > N, err::size_error);
        resize_assume_capacity(new_size);
        return success{};
    }

    // Removes the characters from new_size on, which must not be more than size()
    void shrink(size_type new_size) noexcept
    {
        VX_ASSERT(new_size <= size());
        resize_assume_capacity(new_size);
    }

    // requires: new_size <= capacity(). Characters past the old size are
    // whatever is in the buffer, for the caller to fill in.
    void resize_assume_capacity(size_type new_size) noexcept
    {
        VX_ASSERT(new_size <= N);
        set_size(new_size);
        m_chars[new_size] = T();
    }

    void swap(basic_static_string& other) noexcept
    {
        const basic_static_string tmp = other;
        other = *this;
        *this = tmp;
    }

    //=========================================================================
    // append
    //=========================================================================

    success push_back(T c) noexcept
    {
        VX_RET_ERR_IF(full(), err::size_error);
        push_back_assume_capacity(c);
        return success{};
    }

    // requires: !full()
    void push_back_assume_capacity(T c) noexcept
    {
        const size_type n = size();
        VX_ASSERT(n < N);
        m_chars[n] = c;
        m_chars[n + 1] = T();
        set_size(n + 1);
    }

    success append(T c) noexcept
    {
        return push_back(c);
    }
    success append(size_type count, T c) noexcept
    {
        return splice_fill(size(), 0, count, c);
    }
    success append(const T* s) noexcept
    {
        return append_chars(s, length_of(s));
    }
    success append(const T* s, size_type count) noexcept
    {
        return append_chars(s, count);
    }
    success append(std::initializer_list<T> init) noexcept
    {
        return append_chars(init.begin(), init.size());
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success append(IT first, IT last) noexcept
    {
        return splice_range(size(), 0, first, last);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    success append(const S& other) noexcept
    {
        return append_chars(other.data(), static_cast<size_type>(other.size()));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    success append(const S& other, size_type off, size_type count = npos) noexcept
    {
        VX_RET_ERR_IF(off > static_cast<size_type>(other.size()), err::out_of_range);
        const view_type v = part(other, off, count);
        return append_chars(v.data(), v.size());
    }

    basic_static_string& operator+=(T c) noexcept
    {
        const auto ok = push_back(c);
        VX_VERIFY(ok);
        return *this;
    }

    basic_static_string& operator+=(const T* s) noexcept
    {
        const auto ok = append(s);
        VX_VERIFY(ok);
        return *this;
    }

    basic_static_string& operator+=(std::initializer_list<T> init) noexcept
    {
        const auto ok = append(init);
        VX_VERIFY(ok);
        return *this;
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    basic_static_string& operator+=(const S& other) noexcept
    {
        const auto ok = append(other);
        VX_VERIFY(ok);
        return *this;
    }

    //=========================================================================
    // insert
    //=========================================================================

    expected<iterator, error> insert(size_type off, T c) noexcept
    {
        return at_offset(splice_fill(off, 0, 1, c), off);
    }

    expected<iterator, error> insert(size_type off, size_type count, T c) noexcept
    {
        return at_offset(splice_fill(off, 0, count, c), off);
    }

    expected<iterator, error> insert(size_type off, const T* s) noexcept
    {
        return at_offset(splice(off, 0, s, length_of(s)), off);
    }

    expected<iterator, error> insert(size_type off, const T* s, size_type count) noexcept
    {
        return at_offset(splice(off, 0, s, count), off);
    }

    expected<iterator, error> insert(size_type off, std::initializer_list<T> init) noexcept
    {
        return at_offset(splice(off, 0, init.begin(), init.size()), off);
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    expected<iterator, error> insert(size_type off, IT first, IT last) noexcept
    {
        return at_offset(splice_range(off, 0, first, last), off);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    expected<iterator, error> insert(size_type off, const S& other) noexcept
    {
        return at_offset(splice(off, 0, other.data(), static_cast<size_type>(other.size())), off);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    expected<iterator, error> insert(size_type off, const S& other, size_type other_off, size_type count = npos) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(other_off > static_cast<size_type>(other.size()), err::out_of_range);
        const view_type v = part(other, other_off, count);
        return at_offset(splice(off, 0, v.data(), v.size()), off);
    }

    // By position. These can't report a failure, so running out of room is fatal.
    iterator insert(const_iterator pos, T c) noexcept
    {
        const size_type off = offset_of(pos);
        return verified(splice_fill(off, 0, 1, c), off);
    }

    iterator insert(const_iterator pos, size_type count, T c) noexcept
    {
        const size_type off = offset_of(pos);
        return verified(splice_fill(off, 0, count, c), off);
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    iterator insert(const_iterator pos, IT first, IT last) noexcept
    {
        const size_type off = offset_of(pos);
        return verified(splice_range(off, 0, first, last), off);
    }

    //=========================================================================
    // erase
    //=========================================================================

    // count is clamped to the end of the string
    expected<iterator, error> erase(size_type off = 0, size_type count = npos) noexcept
    {
        return at_offset(splice_fill(off, count, 0, T()), off);
    }

    iterator erase(const_iterator pos) noexcept
    {
        const size_type off = offset_of(pos);
        VX_ASSERT(off < size());
        return verified(splice_fill(off, 1, 0, T()), off);
    }

    iterator erase(const_iterator first, const_iterator last) noexcept
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        const size_type off = offset_of(first);
        return verified(splice_fill(off, static_cast<size_type>(last.ptr() - first.ptr()), 0, T()), off);
    }

    void pop_back() noexcept
    {
        if (!empty())
        {
            pop_back_assume_nonempty();
        }
    }

    // requires: !empty()
    void pop_back_assume_nonempty() noexcept
    {
        VX_ASSERT(!empty());
        set_size(size() - 1);
        m_chars[size()] = T();
    }

    //=========================================================================
    // replace
    //
    // count is clamped to the end of the string.
    //=========================================================================

    success replace(size_type off, size_type count, size_type count2, T c) noexcept
    {
        return splice_fill(off, count, count2, c);
    }

    success replace(size_type off, size_type count, const T* s) noexcept
    {
        return splice(off, count, s, length_of(s));
    }

    success replace(size_type off, size_type count, const T* s, size_type count2) noexcept
    {
        return splice(off, count, s, count2);
    }

    success replace(size_type off, size_type count, std::initializer_list<T> init) noexcept
    {
        return splice(off, count, init.begin(), init.size());
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success replace(size_type off, size_type count, IT first, IT last) noexcept
    {
        return splice_range(off, count, first, last);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    success replace(size_type off, size_type count, const S& other) noexcept
    {
        return splice(off, count, other.data(), static_cast<size_type>(other.size()));
    }

    success replace(const_iterator first, const_iterator last, const T* s) noexcept
    {
        return replace(offset_of(first), static_cast<size_type>(last.ptr() - first.ptr()), s);
    }

    success replace(const_iterator first, const_iterator last, size_type count, T c) noexcept
    {
        return replace(offset_of(first), static_cast<size_type>(last.ptr() - first.ptr()), count, c);
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success replace(const_iterator first, const_iterator last, IT first2, IT last2) noexcept
    {
        return splice_range(offset_of(first), static_cast<size_type>(last.ptr() - first.ptr()), first2, last2);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>)>
    success replace(const_iterator first, const_iterator last, const S& other) noexcept
    {
        return replace(offset_of(first), static_cast<size_type>(last.ptr() - first.ptr()), other);
    }

    //=========================================================================
    // sub strings
    //=========================================================================

    // returns how many characters were copied, 0 if off > size()
    size_type copy(T* dst, size_type count, size_type off = 0) const noexcept
    {
        const view_type v = view(off, count);
        detail::copy_chars(dst, v.data(), v.size());
        return v.size();
    }

    // empty if off > size()
    view_type view(size_type off = 0, size_type count = npos) const noexcept
    {
        return view_type(m_chars, size()).view(off, count);
    }

    basic_static_string substr(size_type off = 0, size_type count = npos) const noexcept
    {
        const view_type v = view(off, count);
        return basic_static_string(v.data(), v.size());
    }

    //=========================================================================
    // compare and search
    //=========================================================================

    int compare(view_type other) const noexcept
    {
        return view().compare(other);
    }
    int compare(const T* s) const noexcept
    {
        return view().compare(s);
    }
    int compare(size_type off, size_type count, view_type other) const noexcept
    {
        return view().view(off, count).compare(other);
    }

    bool contains(view_type other) const noexcept
    {
        return find(other) != npos;
    }
    bool contains(T c) const noexcept
    {
        return find(c) != npos;
    }
    bool contains(const T* s) const noexcept
    {
        return find(s) != npos;
    }

    size_type find(view_type s, size_type off = 0) const noexcept
    {
        return view().find(s, off);
    }
    size_type find(T c, size_type off = 0) const noexcept
    {
        return view().find(c, off);
    }
    size_type find(const T* s, size_type off = 0) const noexcept
    {
        return view().find(s, off);
    }
    size_type find(const T* s, size_type off, size_type count) const noexcept
    {
        return view().find(s, off, count);
    }

    size_type rfind(view_type s, size_type off = npos) const noexcept
    {
        return view().rfind(s, off);
    }
    size_type rfind(T c, size_type off = npos) const noexcept
    {
        return view().rfind(c, off);
    }
    size_type rfind(const T* s, size_type off = npos) const noexcept
    {
        return view().rfind(s, off);
    }
    size_type rfind(const T* s, size_type off, size_type count) const noexcept
    {
        return view().rfind(s, off, count);
    }

    size_type find_first_of(view_type s, size_type off = 0) const noexcept
    {
        return view().find_first_of(s, off);
    }
    size_type find_first_of(T c, size_type off = 0) const noexcept
    {
        return view().find_first_of(c, off);
    }
    size_type find_first_of(const T* s, size_type off = 0) const noexcept
    {
        return view().find_first_of(s, off);
    }
    size_type find_first_of(const T* s, size_type off, size_type count) const noexcept
    {
        return view().find_first_of(s, off, count);
    }

    size_type find_last_of(view_type s, size_type off = npos) const noexcept
    {
        return view().find_last_of(s, off);
    }
    size_type find_last_of(T c, size_type off = npos) const noexcept
    {
        return view().find_last_of(c, off);
    }
    size_type find_last_of(const T* s, size_type off = npos) const noexcept
    {
        return view().find_last_of(s, off);
    }
    size_type find_last_of(const T* s, size_type off, size_type count) const noexcept
    {
        return view().find_last_of(s, off, count);
    }

    size_type find_first_not_of(view_type s, size_type off = 0) const noexcept
    {
        return view().find_first_not_of(s, off);
    }
    size_type find_first_not_of(T c, size_type off = 0) const noexcept
    {
        return view().find_first_not_of(c, off);
    }
    size_type find_first_not_of(const T* s, size_type off = 0) const noexcept
    {
        return view().find_first_not_of(s, off);
    }
    size_type find_first_not_of(const T* s, size_type off, size_type count) const noexcept
    {
        return view().find_first_not_of(s, off, count);
    }

    size_type find_last_not_of(view_type s, size_type off = npos) const noexcept
    {
        return view().find_last_not_of(s, off);
    }
    size_type find_last_not_of(T c, size_type off = npos) const noexcept
    {
        return view().find_last_not_of(c, off);
    }
    size_type find_last_not_of(const T* s, size_type off = npos) const noexcept
    {
        return view().find_last_not_of(s, off);
    }
    size_type find_last_not_of(const T* s, size_type off, size_type count) const noexcept
    {
        return view().find_last_not_of(s, off, count);
    }
};

//=========================================================================
// swap
//=========================================================================

template <typename T, size_t N>
void swap(basic_static_string<T, N>& a, basic_static_string<T, N>& b) noexcept
{
    a.swap(b);
}

//=========================================================================
// binary + operators
//
// The result has the left string's capacity, and overflowing it is fatal.
// Other pairs of string types are covered by str_operators.hpp.
//=========================================================================

template <typename T, size_t N>
basic_static_string<T, N> operator+(const basic_static_string<T, N>& lhs, const basic_static_string<T, N>& rhs) noexcept
{
    basic_static_string<T, N> result(lhs);
    result += rhs;
    return result;
}

template <typename T, size_t N>
basic_static_string<T, N> operator+(const basic_static_string<T, N>& lhs, T rhs) noexcept
{
    basic_static_string<T, N> result(lhs);
    result += rhs;
    return result;
}

template <typename T, size_t N>
basic_static_string<T, N> operator+(T lhs, const basic_static_string<T, N>& rhs) noexcept
{
    basic_static_string<T, N> result(1, lhs);
    result += rhs;
    return result;
}

template <typename T, size_t N>
basic_static_string<T, N> operator+(const basic_static_string<T, N>& lhs, const T* rhs) noexcept
{
    basic_static_string<T, N> result(lhs);
    result += rhs;
    return result;
}

template <typename T, size_t N>
basic_static_string<T, N> operator+(const T* lhs, const basic_static_string<T, N>& rhs) noexcept
{
    basic_static_string<T, N> result(lhs);
    result += rhs;
    return result;
}

//=========================================================================
// comparison operators
//=========================================================================

#define VX_DETAIL_STATIC_STRING_COMPARE(op) \
    template <typename T, size_t N, size_t M> \
    bool operator op(const basic_static_string<T, N>& lhs, const basic_static_string<T, M>& rhs) noexcept \
    { \
        return lhs.compare(rhs) op 0; \
    } \
    template <typename T, size_t N> \
    bool operator op(const basic_static_string<T, N>& lhs, const T* rhs) noexcept \
    { \
        return lhs.compare(rhs) op 0; \
    } \
    template <typename T, size_t N> \
    bool operator op(const T* lhs, const basic_static_string<T, N>& rhs) noexcept \
    { \
        return 0 op rhs.compare(lhs); \
    }

VX_DETAIL_STATIC_STRING_COMPARE(==)
VX_DETAIL_STATIC_STRING_COMPARE(!=)
VX_DETAIL_STATIC_STRING_COMPARE(<)
VX_DETAIL_STATIC_STRING_COMPARE(>)
VX_DETAIL_STATIC_STRING_COMPARE(<=)
VX_DETAIL_STATIC_STRING_COMPARE(>=)

#undef VX_DETAIL_STATIC_STRING_COMPARE

} // namespace str

//=========================================================================

template <size_t N>
using static_string = str::basic_static_string<char, N>;
template <size_t N>
using static_wstring = str::basic_static_string<wchar_t, N>;
#if VX_HAVE_STD_CHAR8_T
template <size_t N>
using static_u8string = str::basic_static_string<char8_t, N>;
#endif // VX_HAVE_STD_CHAR8_T
template <size_t N>
using static_u16string = str::basic_static_string<char16_t, N>;
template <size_t N>
using static_u32string = str::basic_static_string<char32_t, N>;

} // namespace vx
