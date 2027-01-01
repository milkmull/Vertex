#pragma once

#include "vertex/core/algorithm/compare.hpp"
#include "vertex/core/algorithm/copy.hpp"
#include "vertex/core/algorithm/fill.hpp"
#include "vertex/core/algorithm/lifetime.hpp"
#include "vertex/core/algorithm/reorder.hpp"
#include "vertex/core/container/_common/dynamic_array_base.hpp"
#include "vertex/core/container/_common/pointer_iterator.hpp"
#include "vertex/core/container/_common/static_array_base.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/error/verify.hpp"
#include "vertex/core/initializer_list.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/object_lifetime.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace detail {

//=========================================================================
// element operations
//
// These depend only on T, so every capacity shares them. The caller has
// already checked that the result fits.
//=========================================================================

// Opens a gap of `count` slots at `off`. Returns how many slots at the front of
// the gap still hold a (moved-from) object and must be assigned to. The rest of
// the gap is raw memory and must be constructed.
template <typename T>
size_t static_open_gap(T* ptr, size_t size, size_t off, size_t count) noexcept
{
    T* const pos = ptr + off;
    T* const back = ptr + size;
    const size_t affected = size - off;

    if (count == 0 || affected == 0)
    {
        return 0;
    }

    if constexpr (traits::memmove_relocate_is_safe<T*>::value)
    {
        mem::move(pos + count, pos, affected * sizeof(T));
        return 0;
    }
    else
    {
        if (count >= affected)
        {
            range::move_uninitialized(pos + count, pos, affected);
            return affected;
        }

        range::move_uninitialized(back, back - count, count);
        range::move_backward(back, pos, affected - count);
        return count;
    }
}

template <typename T>
VX_NO_INLINE void static_insert_fill(T* ptr, size_t size, size_t off, size_t count, const T& value) noexcept
{
    const size_t live = static_open_gap(ptr, size, off, count);
    range::fill(ptr + off, live, value);
    range::fill_uninitialized(ptr + off + live, count - live, value);
}

template <typename T, typename IT>
VX_NO_INLINE void static_insert_copy(T* ptr, size_t size, size_t off, IT src, size_t count) noexcept
{
    const size_t live = static_open_gap(ptr, size, off, count);
    range::copy_n(ptr + off, src, live);
    range::copy_uninitialized_n(ptr + off + live, vx::next(src, static_cast<ptrdiff_t>(live)), count - live);
}

template <typename T>
void static_erase(T* ptr, size_t size, size_t off, size_t count) noexcept
{
    if (count != 0)
    {
        range::move(ptr + off, ptr + off + count, size - off - count);
        range::destroy(ptr + size - count, count);
    }
}

template <typename T>
VX_NO_INLINE void static_assign_fill(T* ptr, size_t size, size_t count, const T& value) noexcept
{
    if (count > size)
    {
        range::fill(ptr, size, value);
        range::fill_uninitialized(ptr + size, count - size, value);
    }
    else
    {
        range::fill(ptr, count, value);
        range::destroy(ptr + count, size - count);
    }
}

template <typename T, typename IT>
VX_NO_INLINE void static_assign_copy(T* ptr, size_t size, IT src, size_t count) noexcept
{
    if (count > size)
    {
        range::copy_n(ptr, src, size);
        range::copy_uninitialized_n(ptr + size, vx::next(src, static_cast<ptrdiff_t>(size)), count - size);
    }
    else
    {
        range::copy_n(ptr, src, count);
        range::destroy(ptr + count, size - count);
    }
}

// a must be the shorter one
template <typename T>
VX_NO_INLINE void static_swap(T* a, size_t count_a, T* b, size_t count_b) noexcept
{
    range::swap(a, b, count_a);
    range::relocate(a + count_a, b + count_a, count_b - count_a);
}

} // namespace detail

//=========================================================================
// static_vector
//=========================================================================

// A vector with room for exactly N elements stored inside the object. It never
// allocates. Copies and moves are trivial when T allows it.
template <typename T, size_t N>
class static_vector : private detail::static_array_base<T, N>
{
    static_assert(N > 0, "N must not be 0");

    using base = detail::static_array_base<T, N>;
    using stored_size_type = detail::static_size_t<N>;

    template <typename U, size_t M>
    friend class static_vector;

public:

    //=========================================================================
    // member types
    //=========================================================================

    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    using iterator = detail::pointer_iterator<static_vector, T>;
    using const_iterator = detail::pointer_iterator<static_vector, const T>;
    using reverse_iterator = detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = detail::reverse_pointer_iterator<const_iterator>;

private:

    // iterators whose distance can be taken up front and copied from in bulk
    template <typename IT>
    static constexpr bool is_sized_source =
        traits::is_contiguous_iterator_of<IT, T>::value ||
        (traits::has_value_type_of<IT, T>::value && traits::is_forward_iterator<IT>::value);

    template <typename IT>
    static auto unwrap(IT it) noexcept
    {
        if constexpr (traits::is_contiguous_iterator_of<IT, T>::value)
        {
            return mem::to_address(it);
        }
        else
        {
            return it;
        }
    }

    void set_size(size_type n) noexcept
    {
        this->m_size = static_cast<stored_size_type>(n);
    }

    size_type room() const noexcept
    {
        return N - size();
    }

public:

    //=========================================================================
    // constructors
    //=========================================================================

    static_vector() noexcept = default;

    explicit static_vector(size_type count) noexcept
    {
        const auto ok = resize(count);
        VX_VERIFY(ok);
    }

    static_vector(size_type count, const T& value) noexcept
    {
        const auto ok = assign(count, value);
        VX_VERIFY(ok);
    }

    static_vector(std::initializer_list<T> init) noexcept
    {
        const auto ok = assign(init);
        VX_VERIFY(ok);
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static_vector(IT first, IT last) noexcept
    {
        const auto ok = assign(first, last);
        VX_VERIFY(ok);
    }

    // from a smaller one, which always fits
    template <size_t M, VX_REQUIRES((M < N))>
    static_vector(const static_vector<T, M>& other) noexcept
    {
        range::copy_uninitialized_n(data(), other.data(), other.size());
        set_size(other.size());
    }

    //=========================================================================
    // fallible construction
    //=========================================================================

    static expected<static_vector, error> create() noexcept
    {
        return static_vector();
    }

    static expected<static_vector, error> create(size_type count) noexcept
    {
        static_vector v;
        const auto ok = v.resize(count);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

    static expected<static_vector, error> create(size_type count, const T& value) noexcept
    {
        static_vector v;
        const auto ok = v.assign(count, value);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

    static expected<static_vector, error> create(std::initializer_list<T> init) noexcept
    {
        static_vector v;
        const auto ok = v.assign(init);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static expected<static_vector, error> create(IT first, IT last) noexcept
    {
        static_vector v;
        const auto ok = v.assign(first, last);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

    //=========================================================================
    // assign
    //=========================================================================

    static_vector& operator=(std::initializer_list<T> init) noexcept
    {
        const auto ok = assign(init);
        VX_VERIFY(ok);
        return *this;
    }

    success assign(size_type count, const T& value) noexcept
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        VX_RET_ERR_IF(count > N, err::size_error);
        detail::static_assign_fill(data(), size(), count, value);
        set_size(count);
        return success{};
    }

    success assign(const_pointer src, size_type count) noexcept
    {
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(src, src + count);
        VX_RET_ERR_IF(count > N, err::size_error);
        detail::static_assign_copy(data(), size(), src, count);
        set_size(count);
        return success{};
    }

    success assign(std::initializer_list<T> init) noexcept
    {
        return assign(init.begin(), init.size());
    }

    // With single pass iterators, an overflow leaves the first N elements.
    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success assign(IT first, IT last) noexcept
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first, last);

        if constexpr (is_sized_source<IT>)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            VX_RET_ERR_IF(count > N, err::size_error);
            detail::static_assign_copy(data(), size(), unwrap(first), count);
            set_size(count);
        }
        else
        {
            clear();
            for (; first != last; ++first)
            {
                const auto ok = emplace_back(*first);
                VX_RET_ERR_IF(!ok, ok.error());
            }
        }

        return success{};
    }

    //=========================================================================
    // element access
    //=========================================================================

    reference front() noexcept
    {
        VX_ASSERT(!empty());
        return *data();
    }

    const_reference front() const noexcept
    {
        VX_ASSERT(!empty());
        return *data();
    }

    reference back() noexcept
    {
        VX_ASSERT(!empty());
        return data()[size() - 1];
    }

    const_reference back() const noexcept
    {
        VX_ASSERT(!empty());
        return data()[size() - 1];
    }

    pointer data() noexcept
    {
        return this->slots();
    }

    const_pointer data() const noexcept
    {
        return this->slots();
    }

    reference operator[](size_type i) noexcept
    {
        VX_ASSERT(i < size());
        return data()[i];
    }

    const_reference operator[](size_type i) const noexcept
    {
        VX_ASSERT(i < size());
        return data()[i];
    }

    expected<reference, error> at(size_type i) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= size(), err::out_of_range);
        return operator[](i);
    }

    expected<const_reference, error> at(size_type i) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= size(), err::out_of_range);
        return operator[](i);
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() noexcept
    {
        return iterator(data());
    }
    const_iterator begin() const noexcept
    {
        return const_iterator(data());
    }
    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    iterator end() noexcept
    {
        return iterator(data() + size());
    }
    const_iterator end() const noexcept
    {
        return const_iterator(data() + size());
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
        return this->m_size == 0;
    }
    bool full() const noexcept
    {
        return size() == N;
    }
    size_type size() const noexcept
    {
        return this->m_size;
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

    // reserve and shrink_to_fit exist so generic code can use either vector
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
        range::destroy(data(), size());
        set_size(0);
    }

    void swap(static_vector& other) noexcept
    {
        const size_type a = size();
        const size_type b = other.size();

        if (a <= b)
        {
            detail::static_swap(data(), a, other.data(), b);
        }
        else
        {
            detail::static_swap(other.data(), b, data(), a);
        }

        set_size(b);
        other.set_size(a);
    }

    //=========================================================================
    // resize
    //=========================================================================

    // trivial elements added here are left uninitialized
    success resize(size_type new_size) noexcept
    {
        VX_RET_ERR_IF(new_size > N, err::size_error);

        if (new_size > size())
        {
            range::construct(data() + size(), new_size - size());
        }
        else
        {
            range::destroy(data() + new_size, size() - new_size);
        }

        set_size(new_size);
        return success{};
    }

    success resize(size_type new_size, const T& value) noexcept
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        VX_RET_ERR_IF(new_size > N, err::size_error);

        if (new_size > size())
        {
            range::fill_uninitialized(data() + size(), new_size - size(), value);
        }
        else
        {
            range::destroy(data() + new_size, size() - new_size);
        }

        set_size(new_size);
        return success{};
    }

    //=========================================================================
    // append
    //=========================================================================

    // Appending never moves existing elements, so args may refer to them.
    template <typename... Args>
    expected<iterator, error> emplace_back(Args&&... args) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(full(), err::size_error);
        return emplace_back_assume_capacity(vx::forward<Args>(args)...);
    }

    expected<iterator, error> push_back(const T& value) noexcept
    {
        return emplace_back(value);
    }

    expected<iterator, error> push_back(T&& value) noexcept
    {
        return emplace_back(vx::move(value));
    }

    // requires: !full()
    template <typename... Args>
    iterator emplace_back_assume_capacity(Args&&... args) noexcept
    {
        // Local copy of size on purpose, see basic_vector::emplace_back.
        const size_type n = size();
        VX_ASSERT(n < N);

        pointer dst = data() + n;
        mem::construct_in_place(dst, vx::forward<Args>(args)...);
        set_size(n + 1);
        return iterator(dst);
    }

    // requires: !full()
    void push_back_assume_capacity(const T& value) noexcept
    {
        emplace_back_assume_capacity(value);
    }

    void push_back_assume_capacity(T&& value) noexcept
    {
        emplace_back_assume_capacity(vx::move(value));
    }

    // requires: count <= capacity() - size()
    iterator append_assume_capacity(const_pointer src, size_type count) noexcept
    {
        VX_ASSERT(count <= room());
        pointer dst = data() + size();
        range::copy_uninitialized_n(dst, src, count);
        set_size(size() + count);
        return iterator(dst);
    }

    //=========================================================================
    // insert, checked
    //=========================================================================

    template <typename... Args>
    expected<iterator, error> emplace(size_type off, Args&&... args) noexcept
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_PACK(args...);
        VX_RET_UNEXPECTED_ERR_IF(off > size(), err::out_of_range);
        VX_RET_UNEXPECTED_ERR_IF(full(), err::size_error);
        return emplace_at(off, vx::forward<Args>(args)...);
    }

    expected<iterator, error> insert(size_type off, const T& value) noexcept
    {
        return emplace(off, value);
    }

    expected<iterator, error> insert(size_type off, T&& value) noexcept
    {
        return emplace(off, vx::move(value));
    }

    expected<iterator, error> insert(size_type off, size_type count, const T& value) noexcept
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        VX_RET_UNEXPECTED_ERR_IF(off > size(), err::out_of_range);
        VX_RET_UNEXPECTED_ERR_IF(count > room(), err::size_error);
        detail::static_insert_fill(data(), size(), off, count, value);
        set_size(size() + count);
        return iterator(data() + off);
    }

    expected<iterator, error> insert(size_type off, std::initializer_list<T> init) noexcept
    {
        return insert(off, init.begin(), init.end());
    }

    // On failure nothing is inserted.
    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    expected<iterator, error> insert(size_type off, IT first, IT last) noexcept
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first, last);
        VX_RET_UNEXPECTED_ERR_IF(off > size(), err::out_of_range);

        if constexpr (is_sized_source<IT>)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            VX_RET_UNEXPECTED_ERR_IF(count > room(), err::size_error);
            detail::static_insert_copy(data(), size(), off, unwrap(first), count);
            set_size(size() + count);
        }
        else
        {
            // append, then rotate into place
            const size_type old_size = size();
            for (; first != last; ++first)
            {
                if (full())
                {
                    break;
                }
                emplace_back_assume_capacity(*first);
            }

            if (first != last) // didn't fit: undo
            {
                erase_n(old_size, size() - old_size);
                VX_RET_UNEXPECTED_ERR_IF(true, err::size_error);
            }
            range::rotate(data() + off, data() + old_size, data() + size());
        }

        return iterator(data() + off);
    }

    // requires: off <= size() && !full()
    iterator insert_assume_capacity(size_type off, const T& value) noexcept
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        VX_ASSERT(off <= size());
        VX_ASSERT(!full());
        return emplace_at(off, value);
    }

    //=========================================================================
    // insert, by position
    //
    // These can't report a failure, so running out of room is fatal.
    //=========================================================================

    template <typename... Args>
    iterator emplace(const_iterator pos, Args&&... args) noexcept
    {
        VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos);
        return position(emplace(offset_of(pos), vx::forward<Args>(args)...));
    }

    iterator insert(const_iterator pos, const T& value) noexcept
    {
        return emplace(pos, value);
    }

    iterator insert(const_iterator pos, T&& value) noexcept
    {
        return emplace(pos, vx::move(value));
    }

    iterator insert(const_iterator pos, size_type count, const T& value) noexcept
    {
        VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos);
        return position(insert(offset_of(pos), count, value));
    }

    iterator insert(const_iterator pos, std::initializer_list<T> init) noexcept
    {
        VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos);
        return position(insert(offset_of(pos), init));
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    iterator insert(const_iterator pos, IT first, IT last) noexcept
    {
        VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos);
        return position(insert(offset_of(pos), first, last));
    }

private:

    size_type offset_of(const_iterator pos) const noexcept
    {
        return static_cast<size_type>(pos.ptr() - data());
    }

    static iterator position(const expected<iterator, error>& result) noexcept
    {
        VX_VERIFY(result.has_value());
        return result.value();
    }

    template <typename... Args>
    iterator emplace_at(size_type off, Args&&... args) noexcept
    {
        pointer pos = data() + off;
        const size_type live = detail::static_open_gap(data(), size(), off, 1);

        if (live != 0)
        {
            *pos = mem::make_value<T>(vx::forward<Args>(args)...);
        }
        else
        {
            mem::construct_in_place(pos, vx::forward<Args>(args)...);
        }

        set_size(size() + 1);
        return iterator(pos);
    }

    iterator erase_n(size_type off, size_type count) noexcept
    {
        detail::static_erase(data(), size(), off, count);
        set_size(size() - count);
        return iterator(data() + off);
    }

public:

    //=========================================================================
    // erase
    //=========================================================================

    expected<iterator, error> erase(size_type off) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(off >= size(), err::out_of_range);
        return erase_n(off, 1);
    }

    expected<iterator, error> erase(size_type off, size_type count) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(off > size() || count > size() - off, err::out_of_range);
        return erase_n(off, count);
    }

    iterator erase(const_iterator pos) noexcept
    {
        VX_DETAIL_ASSERT_CONTIG_ERASABLE_POSITION(pos);
        return erase_n(offset_of(pos), 1);
    }

    iterator erase(const_iterator first, const_iterator last) noexcept
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);
        return erase_n(offset_of(first), static_cast<size_type>(last.ptr() - first.ptr()));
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
        mem::destroy_in_place(data() + size());
    }

    // requires: off < size(). Does not preserve order.
    void erase_unordered_assume_in_range(size_type off) noexcept
    {
        VX_ASSERT(off < size());
        pointer last = data() + size() - 1;
        if (data() + off != last) // avoid self-move-assignment
        {
            data()[off] = vx::move(*last);
        }
        pop_back_assume_nonempty();
    }

    // requires: new_size <= capacity(); every slot in [0, new_size) holds a
    // live object, and any slots dropped from the end were already destroyed.
    void set_size_assume_constructed(size_type new_size) noexcept
    {
        VX_ASSERT(new_size <= N);
        set_size(new_size);
    }
};

//=========================================================================
// swap and comparison
//=========================================================================

template <typename T, size_t N>
void swap(static_vector<T, N>& a, static_vector<T, N>& b) noexcept
{
    a.swap(b);
}

template <typename T, size_t N, size_t M>
bool operator==(const static_vector<T, N>& lhs, const static_vector<T, M>& rhs) noexcept
{
    return range::equal(lhs.data(), lhs.size(), rhs.data(), rhs.size());
}

template <typename T, size_t N, size_t M>
bool operator!=(const static_vector<T, N>& lhs, const static_vector<T, M>& rhs) noexcept
{
    return !(lhs == rhs);
}

template <typename T, size_t N, size_t M>
bool operator<(const static_vector<T, N>& lhs, const static_vector<T, M>& rhs) noexcept
{
    return range::compare(lhs.data(), lhs.size(), rhs.data(), rhs.size()) < 0;
}

template <typename T, size_t N, size_t M>
bool operator>(const static_vector<T, N>& lhs, const static_vector<T, M>& rhs) noexcept
{
    return rhs < lhs;
}

template <typename T, size_t N, size_t M>
bool operator<=(const static_vector<T, N>& lhs, const static_vector<T, M>& rhs) noexcept
{
    return !(rhs < lhs);
}

template <typename T, size_t N, size_t M>
bool operator>=(const static_vector<T, N>& lhs, const static_vector<T, M>& rhs) noexcept
{
    return !(lhs < rhs);
}

} // namespace vx
