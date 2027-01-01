#pragma once

#include "vertex/core/algorithm/compare.hpp"
#include "vertex/core/algorithm/copy.hpp"
#include "vertex/core/algorithm/fill.hpp"
#include "vertex/core/algorithm/lifetime.hpp"
#include "vertex/core/algorithm/reorder.hpp"
#include "vertex/core/container/_common/compressed_pair.hpp"
#include "vertex/core/container/_common/dynamic_array_base.hpp"
#include "vertex/core/container/_common/pointer_iterator.hpp"
#include "vertex/core/container/growth_policy.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/error/verify.hpp"
#include "vertex/core/initializer_list.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/allocator_traits.hpp"
#include "vertex/core/memory/object_lifetime.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_trivially_copyable.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/utility.hpp"

namespace vx {

template <typename T, typename Allocator>
class basic_vector
{
    //=========================================================================
    // member types
    //=========================================================================

private:

    static_assert(
        (traits::is_same<T, typename Allocator::value_type>::value),
        "Allocator value type must match T");

    using data_type = detail::dynamic_array_data<T>;
    using alloc_traits = mem::allocator_traits<Allocator>;

public:

    using allocator_type = Allocator;
    using growth_policy = ratio_growth_policy<2>;

    using value_type = typename data_type::value_type;
    using pointer = typename data_type::pointer;
    using const_pointer = typename data_type::const_pointer;
    using reference = typename data_type::reference;
    using const_reference = typename data_type::const_reference;
    using size_type = typename data_type::size_type;
    using difference_type = typename data_type::difference_type;

    using iterator = detail::pointer_iterator<basic_vector, T>;
    using const_iterator = detail::pointer_iterator<basic_vector, const T>;
    using reverse_iterator = detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = detail::reverse_pointer_iterator<const_iterator>;

private:

    // growth is a single reallocate call: no element loop, no separate free
    static constexpr bool use_reallocate =
        traits::is_trivially_copyable<T>::value && mem::allocator_can_reallocate<Allocator>::value;

    enum class construct_method
    {
        single,        // construct a single value
        default_range, // construct from size
        fill_range,    // fill range
        copy_range     // copy range (no overlap, source stays valid)
    };

    // holds the allocator alongside the data_type; empty-base-optimized when
    // allocator_type is stateless, so sizeof(basic_vector) is unaffected in that case
    detail::compressed_pair<allocator_type, data_type> m_storage;

    allocator_type& m_allocator() noexcept
    {
        return m_storage.first();
    }
    const allocator_type& m_allocator() const noexcept
    {
        return m_storage.first();
    }

    data_type& m_data() noexcept
    {
        return m_storage.second;
    }
    const data_type& m_data() const noexcept
    {
        return m_storage.second;
    }

    //=========================================================================
    // construction helpers
    //=========================================================================

    template <construct_method M, typename... Args>
    success construct_n(size_type count, Args&&... args)
    {
        if (!count)
        {
            return success{};
        }

        VX_RET_ERR_IF(count > max_size(), err::size_error);

        pointer new_ptr = m_allocator().allocate(count);
        VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

        if constexpr (M == construct_method::default_range)
        {
            range::construct(new_ptr, count);
        }
        else if constexpr (M == construct_method::fill_range)
        {
            range::fill_uninitialized(new_ptr, count, vx::forward<Args>(args)...);
        }
        else // if constexpr (M == construct_method::copy_range)
        {
            // copy elements from the source to my basic_vector, memcpy is safe
            static_assert(M == construct_method::copy_range, "invalid tag");
            range::copy_uninitialized_n(new_ptr, vx::forward<Args>(args)..., count);
        }

        m_data().ptr = new_ptr;
        m_data().size = count;
        m_data().capacity = count;

        return success{};
    }

    template <typename op_growth_policy, typename IT1, typename IT2>
    success append_range(IT1 first, const IT2 last)
    {
        for (; first != last; ++first)
        {
            const auto ok = emplace_back<op_growth_policy>(*first);
            VX_RET_ERR_IF(!ok, ok.error());
        }

        return success{};
    }

    struct uninitialized_tag
    {};

    basic_vector(uninitialized_tag, const allocator_type& alloc) noexcept
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {}

public:

    //=========================================================================
    // constructors
    //=========================================================================

    basic_vector() noexcept(noexcept(allocator_type()))
        : m_storage(detail::zero_then_variadic_args_tag{})
    {}

    explicit basic_vector(const allocator_type& alloc) noexcept
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {}

    explicit basic_vector(size_type count, const allocator_type& alloc = allocator_type())
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {
        const auto ok = construct_n<construct_method::default_range>(count);
        VX_VERIFY(ok);
    }

    basic_vector(const size_type count, const T& value, const allocator_type& alloc = allocator_type())
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {
        const auto ok = construct_n<construct_method::fill_range>(count, value);
        VX_VERIFY(ok);
    }

    basic_vector(std::initializer_list<T> init, const allocator_type& alloc = allocator_type())
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {
        const auto ok = construct_n<construct_method::copy_range>(init.size(), init.begin());
        VX_VERIFY(ok);
    }

    basic_vector(const basic_vector& other)
        : m_storage(detail::one_then_variadic_args_tag{}, other.m_allocator())
    {
        const auto ok = construct_n<construct_method::copy_range>(
            other.m_data().size,
            other.m_data().ptr);
        VX_VERIFY(ok);
    }

    basic_vector(const basic_vector& other, const allocator_type& alloc)
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {
        const auto ok = construct_n<construct_method::copy_range>(
            other.m_data().size,
            other.m_data().ptr);
        VX_VERIFY(ok);
    }

    // move takes over the source's allocator along with its data_type, since
    // the data_type must always be freed by the allocator that produced it
    basic_vector(basic_vector&& other) noexcept
        : m_storage(detail::one_then_variadic_args_tag{}, vx::move(other.m_allocator()))
    {
        m_data().acquire(other.m_data());
    }

    basic_vector(basic_vector&& other, const allocator_type& alloc) noexcept
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {
        VX_ASSERT(alloc_traits::equal(alloc, other.m_allocator()));
        m_data().acquire(other.m_data());
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    basic_vector(IT first, IT last, const allocator_type& alloc = allocator_type())
        : m_storage(detail::one_then_variadic_args_tag{}, alloc)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        success ok;

        if constexpr (traits::is_contiguous_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            ok = construct_n<construct_method::copy_range>(count, mem::to_address(first));
        }
        else if constexpr (traits::has_value_type_of<IT, T>::value && traits::is_forward_iterator<IT>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            ok = construct_n<construct_method::copy_range>(count, first);
        }
        else
        {
            ok = append_range<growth_policy>(first, last);
        }

        VX_VERIFY(ok);
    }

    //=========================================================================
    // fallible construction
    //=========================================================================

    static expected<basic_vector, error> create(const allocator_type& alloc = allocator_type())
    {
        return basic_vector(uninitialized_tag{}, alloc);
    }

    static expected<basic_vector, error> create(size_type count, const allocator_type& alloc = allocator_type())
    {
        basic_vector v(uninitialized_tag{}, alloc);
        const auto ok = v.template construct_n<construct_method::default_range>(count);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

    static expected<basic_vector, error> create(size_type count, const T& value, const allocator_type& alloc = allocator_type())
    {
        basic_vector v(uninitialized_tag{}, alloc);
        const auto ok = v.template construct_n<construct_method::fill_range>(count, value);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

    static expected<basic_vector, error> create(std::initializer_list<T> init, const allocator_type& alloc = allocator_type())
    {
        basic_vector v(uninitialized_tag{}, alloc);
        const auto ok = v.template construct_n<construct_method::copy_range>(init.size(), init.begin());
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

    static expected<basic_vector, error> create(const basic_vector& other, const allocator_type& alloc = allocator_type())
    {
        basic_vector v(uninitialized_tag{}, alloc);
        const auto ok = v.template construct_n<construct_method::copy_range>(
            other.m_data().size,
            other.m_data().ptr);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

    static expected<basic_vector, error> create(basic_vector&& other) noexcept
    {
        basic_vector v(vx::move(other));
        return v;
    }

    static expected<basic_vector, error> create(basic_vector&& other, const allocator_type& alloc) noexcept
    {
        basic_vector v(vx::move(other), alloc);
        return v;
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static expected<basic_vector, error> create(IT first, IT last, const allocator_type& alloc = allocator_type())
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        basic_vector v(uninitialized_tag{}, alloc);

        success ok;
        if constexpr (traits::is_contiguous_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            ok = v.template construct_n<construct_method::copy_range>(count, mem::to_address(first));
        }
        else if constexpr (traits::has_value_type_of<IT, T>::value && traits::is_forward_iterator<IT>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            ok = v.template construct_n<construct_method::copy_range>(count, first);
        }
        else
        {
            ok = v.template append_range<growth_policy>(first, last);
        }

        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return v;
    }

private:

    //=========================================================================
    // destructor helpers
    //=========================================================================

    void destroy_range()
    {
        auto& ptr = m_data().ptr;
        const auto size = m_data().size;
        const auto capacity = m_data().capacity;

        if (ptr)
        {
            range::destroy(ptr, size);
            m_allocator().deallocate(ptr, capacity);
        }
    }

public:

    //=========================================================================
    // destructor
    //=========================================================================

    ~basic_vector()
    {
        destroy_range();
    }

    //=========================================================================
    // allocator
    //=========================================================================

    allocator_type get_allocator() const noexcept
    {
        return m_allocator();
    }

private:

    //=========================================================================
    // assignment helpers
    //=========================================================================

    template <construct_method M, typename Arg>
    success assign_from(const size_type count, Arg&& arg)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        if (count > capacity)
        {
            VX_RET_ERR_IF(count > max_size(), err::size_error);
            pointer new_ptr = m_allocator().allocate(count);
            VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

            destroy_range();

            ptr = new_ptr;
            capacity = count;
            size = count;

            if constexpr (M == construct_method::fill_range)
            {
                range::fill_uninitialized(ptr, count, arg);
            }
            else
            {
                static_assert(M == construct_method::copy_range, "invalid tag");
                range::copy_uninitialized_n(ptr, arg, count);
            }

            return success{};
        }

        if (count > size)
        {
            const size_type tail_count = count - size;

            if constexpr (M == construct_method::fill_range)
            {
                auto mid = range::fill(ptr, size, arg);
                range::fill_uninitialized(mid, tail_count, arg);
            }
            else
            {
                static_assert(M == construct_method::copy_range, "invalid tag");
                auto mid = range::copy_n(ptr, arg, size);
                range::copy_uninitialized_n(mid, vx::next(arg, size), tail_count);
            }
        }
        else
        {
            pointer mid;

            if constexpr (M == construct_method::fill_range)
            {
                mid = range::fill(ptr, count, arg);
            }
            else // copy_range
            {
                static_assert(M == construct_method::copy_range, "invalid tag");
                mid = range::copy_n(ptr, arg, count);
            }

            range::destroy(mid, size - count);
        }

        size = count;
        return success{};
    }

    template <typename op_growth_policy, typename IT1, typename IT2>
    success assign_range(IT1 first, IT2 last)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        size_type i = 0;
        for (; first != last && i != size; ++first, ++i)
        {
            ptr[i] = *first;
        }

        range::destroy(ptr + i, size - i);
        size = i;
        return append_range<op_growth_policy>(first, last);
    }

public:

    //=========================================================================
    // assignment operators
    //=========================================================================

    basic_vector& operator=(const basic_vector& other)
    {
        if (this == &other)
        {
            return *this;
        }

        const auto ok = assign_from<construct_method::copy_range>(other.m_data().size, other.m_data().ptr);
        VX_VERIFY(ok);
        return *this;
    }

    basic_vector& operator=(basic_vector&& other) noexcept
    {
        if (this == &other)
        {
            return *this;
        }

        destroy_range();
        m_allocator() = vx::move(other.m_allocator());
        m_data().acquire(other.m_data());

        return *this;
    }

    basic_vector& operator=(std::initializer_list<T> init)
    {
        const auto ok = assign_from<construct_method::copy_range>(init.size(), init.begin());
        VX_VERIFY(ok);
        return *this;
    }

    //=========================================================================
    // assign
    //=========================================================================

    success assign(const basic_vector& other)
    {
        VX_ASSERT(this != &other);
        return assign_from<construct_method::copy_range>(other.m_data().size, other.m_data().ptr);
    }

    success assign(basic_vector&& other) noexcept
    {
        operator=(vx::move(other));
        return success{};
    }

    success assign(std::initializer_list<T> init)
    {
        return assign_from<construct_method::copy_range>(init.size(), init.begin());
    }

    success assign(const_pointer ptr, size_type count)
    {
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(ptr, ptr + count);
        return assign_from<construct_method::copy_range>(count, ptr);
    }

    success assign(size_type count, const T& value)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return assign_from<construct_method::fill_range>(count, value);
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success assign(IT first, IT last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first, last);

        if constexpr (traits::is_contiguous_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return assign_from<construct_method::copy_range>(count, mem::to_address(first));
        }
        else if constexpr (traits::has_value_type_of<IT, T>::value && traits::is_forward_iterator<IT>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return assign_from<construct_method::copy_range>(count, first);
        }
        else
        {
            return assign_range<growth_policy>(first, last);
        }
    }

    //=========================================================================
    // element access
    //=========================================================================

    T& front() noexcept
    {
        VX_ASSERT(!empty());
        return *m_data().ptr;
    }

    const T& front() const noexcept
    {
        VX_ASSERT(!empty());
        return *m_data().ptr;
    }

    T& back() noexcept
    {
        VX_ASSERT(!empty());
        return m_data().ptr[m_data().size - 1];
    }

    const T& back() const noexcept
    {
        VX_ASSERT(!empty());
        return m_data().ptr[m_data().size - 1];
    }

    pointer data() noexcept
    {
        return m_data().ptr;
    }

    const_pointer data() const noexcept
    {
        return m_data().ptr;
    }

    reference operator[](size_type i) noexcept
    {
        VX_ASSERT(i < m_data().size);
        return m_data().ptr[i];
    }

    const_reference operator[](size_type i) const noexcept
    {
        VX_ASSERT(i < m_data().size);
        return m_data().ptr[i];
    }

    expected<reference, error> at(size_type i) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= m_data().size, err::out_of_range);
        return operator[](i);
    }

    expected<const_reference, error> at(size_type i) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= m_data().size, err::out_of_range);
        return operator[](i);
    }

    //=========================================================================
    // iterators
    //=========================================================================

    iterator begin() noexcept
    {
        return iterator(m_data().ptr);
    }

    const_iterator begin() const noexcept
    {
        return const_iterator(m_data().ptr);
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    iterator end() noexcept
    {
        return iterator(m_data().ptr + m_data().size);
    }

    const_iterator end() const noexcept
    {
        return const_iterator(m_data().ptr + m_data().size);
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
    // memory
    //=========================================================================

    void clear()
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        range::destroy(ptr, size);
        size = 0;
    }

    void clear_and_deallocate()
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        destroy_range();

        ptr = nullptr;
        size = 0;
        capacity = 0;
    }

    success shrink_to_fit()
    {
        auto& d = m_data();

        if (d.size == d.capacity)
        {
            return success{};
        }

        // allocate(0) is not allowed, so an empty vector just releases its buffer
        if (d.size == 0)
        {
            clear_and_deallocate();
            return success{};
        }

        return reallocate(d.size);
    }

    void swap(basic_vector& other) noexcept
    {
        vx::swap(m_storage, other.m_storage);
    }

    //=========================================================================
    // size
    //=========================================================================

    bool empty() const noexcept
    {
        return m_data().size == 0;
    }

    size_type size() const noexcept
    {
        return m_data().size;
    }

    size_type size_bytes() const noexcept
    {
        return size() * sizeof(T);
    }

    constexpr size_type max_size() const noexcept
    {
        return static_cast<size_type>(mem::allocator_traits<allocator_type>::max_size(m_allocator()));
    }

    //=========================================================================
    // capacity
    //=========================================================================

    size_type capacity() const noexcept
    {
        return m_data().capacity;
    }

private:

    // Frees the buffer without destroying anything, for after a relocate.
    void deallocate_buffer() noexcept
    {
        if (m_data().ptr)
        {
            m_allocator().deallocate(m_data().ptr, m_data().capacity);
        }
    }

    //=========================================================================
    // reallocate
    //=========================================================================

    success reallocate(size_type new_capacity)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        VX_ASSERT(new_capacity >= size);

        if constexpr (use_reallocate)
        {
            pointer new_ptr = m_allocator().reallocate(ptr, capacity, new_capacity);
            VX_RET_ERR_IF(!new_ptr, err::out_of_memory);
            ptr = new_ptr;
        }
        else
        {
            pointer new_ptr = m_allocator().allocate(new_capacity);
            VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

            range::relocate(new_ptr, ptr, size);
            deallocate_buffer();
            ptr = new_ptr;
        }

        capacity = new_capacity;

        return success{};
    }

public:

    //=========================================================================
    // reserve
    //=========================================================================

    success reserve(size_type new_capacity)
    {
        if (new_capacity > m_data().capacity)
        {
            VX_RET_ERR_IF(new_capacity > max_size(), err::size_error);
            return reallocate(new_capacity);
        }

        return success{};
    }

private:

    //=========================================================================
    // resize
    //=========================================================================

    template <typename... Args>
    success resize_reallocate(const size_type new_size, Args&&... args)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        VX_RET_ERR_IF(new_size > max_size(), err::size_error);
        pointer new_ptr;

        if constexpr (use_reallocate)
        {
            new_ptr = m_allocator().reallocate(ptr, capacity, new_size);
            VX_RET_ERR_IF(!new_ptr, err::out_of_memory);
            ptr = new_ptr;
        }
        else
        {
            new_ptr = m_allocator().allocate(new_size);
            VX_RET_ERR_IF(!new_ptr, err::out_of_memory);
        }

        const size_type grow_count = new_size - size;
        pointer end_ptr = new_ptr + size;

        if constexpr (sizeof...(Args) == 0)
        {
            range::construct(end_ptr, grow_count);
        }
        else // if constexpr(sizeof...(Args) == 1)
        {
            static_assert(sizeof...(Args) == 1, "Invalid arguments");
            range::fill_uninitialized(end_ptr, grow_count, vx::forward<Args>(args)...);
        }

        if constexpr (!use_reallocate)
        {
            range::relocate(new_ptr, ptr, size);
            deallocate_buffer();
            ptr = new_ptr;
        }

        size = new_size;
        capacity = new_size;

        return success{};
    }

    template <typename... Args>
    success resize_impl(const size_type new_size, Args&&... args)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        // trim
        if (new_size < size)
        {
            const size_type shrink_count = size - new_size;
            pointer end_ptr = ptr + new_size;
            range::destroy(end_ptr, shrink_count);
        }

        if (new_size > size)
        {
            if (new_size > capacity)
            {
                // seems to be slightly faster to call this rather than inlining
                return resize_reallocate(new_size, vx::forward<Args>(args)...);
            }
            else
            {
                const size_type grow_count = new_size - size;
                pointer end_ptr = ptr + size;

                if constexpr (sizeof...(Args) == 0)
                {
                    range::construct(end_ptr, grow_count);
                }
                else // if constexpr(sizeof...(Args) == 1)
                {
                    static_assert(sizeof...(Args) == 1, "Invalid arguments");
                    range::fill_uninitialized(end_ptr, grow_count, vx::forward<Args>(args)...);
                }
            }
        }

        size = new_size;
        return success{};
    }

public:

    template <typename U>
    success resize(const size_type count, const U& value)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return resize_impl(count, value);
    }

    success resize(const size_type count)
    {
        return resize_impl(count);
    }

private:

    //=========================================================================
    // insert
    //=========================================================================

    // Shifts [pos, end) forward by `count` slots to open a gap for insertion.
    // Requires: count <= capacity - size.
    // Returns how many slots at the front of the gap still hold a (moved-from)
    // object and must be assigned to. The rest of the gap is raw memory and must
    // be constructed. Trivially movable types treat the whole gap as raw.
    size_type insert_capacity_shift(pointer pos, size_type count)
    {
        pointer back = m_data().ptr + m_data().size;
        const size_type affected = static_cast<size_type>(back - pos);

        if (count == 0 || affected == 0)
        {
            return 0;
        }

        if constexpr (traits::memmove_relocate_is_safe<pointer>::value)
        {
            // single memmove, no per-element work
            mem::move(pos + count, pos, affected * sizeof(T));
            return 0;
        }
        else
        {
            if (count >= affected)
            {
                // the whole tail lands in raw memory
                range::move_uninitialized(pos + count, pos, affected);
                return affected;
            }

            // the last `count` elements land in raw memory, the others in live slots
            range::move_uninitialized(back, back - count, count);
            range::move_backward(back, pos, affected - count);
            return count;
        }
    }

    template <construct_method M, typename... Args>
    pointer insert_capacity(pointer pos, size_type count, Args&&... args)
    {
        const size_type live = insert_capacity_shift(pos, count);

        if constexpr (M == construct_method::single)
        {
            if (live != 0)
            {
                *pos = mem::make_value<T>(vx::forward<Args>(args)...);
            }
            else if (count != 0)
            {
                mem::construct_in_place(pos, vx::forward<Args>(args)...);
            }
        }
        else if constexpr (M == construct_method::fill_range)
        {
            range::fill(pos, live, args...);
            range::fill_uninitialized(pos + live, count - live, args...);
        }
        else // if constexpr (M == construct_method::copy_range)
        {
            static_assert(M == construct_method::copy_range, "invalid tag");
            range::copy_n(pos, args..., live);
            range::copy_uninitialized_n(pos + live, vx::next(args..., live), count - live);
        }

        m_data().size += count;
        return pos;
    }

    template <typename op_growth_policy, construct_method M, typename... Args>
    VX_NO_INLINE expected<pointer, error> insert_reallocate(pointer pos, size_type count, Args&&... args) noexcept
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        VX_RET_UNEXPECTED_ERR_IF(count > max_size() - size, err::size_error);
        const size_type new_size = size + count;
        const size_type new_capacity = op_growth_policy::next_capacity(capacity, new_size, max_size());
        VX_ASSERT(new_capacity > capacity);

        pointer new_ptr = m_allocator().allocate(new_capacity);
        VX_RET_UNEXPECTED_ERR_IF(!new_ptr, err::out_of_memory);

        const size_type off = static_cast<size_type>(pos - ptr);
        pointer dst = new_ptr + off;


        // Construct the inserted element(s) first, while the old buffer is still intact.
        if constexpr (M == construct_method::single)
        {
            mem::construct_in_place(dst, vx::forward<Args>(args)...);
        }
        else if constexpr (M == construct_method::fill_range)
        {
            range::fill_uninitialized(dst, count, vx::forward<Args>(args)...);
        }
        else // if constexpr (M == construct_method::copy_range)
        {
            static_assert(M == construct_method::copy_range, "invalid tag");
            range::copy_uninitialized_n(dst, vx::forward<Args>(args)..., count);
        }

        // move the old elements over only now, so args were read from intact memory
        range::relocate(new_ptr, ptr, off);
        range::relocate(dst + count, pos, size - off);
        deallocate_buffer();

        ptr = new_ptr;
        size = new_size;
        capacity = new_capacity;

        return dst;
    }

    // Offsett based insertion with runtime range checks.
    template <typename op_growth_policy, construct_method M, typename... Args>
    expected<iterator, error> insert_checked(size_type off, size_type count, Args&&... args)
    {
        VX_RET_UNEXPECTED_ERR_IF(off > m_data().size, err::out_of_range);
        pointer ptr = m_data().ptr + off;

        const size_type available = m_data().capacity - m_data().size;
        if (count <= available)
        {
            ptr = insert_capacity<M>(ptr, count, vx::forward<Args>(args)...);
            return iterator(ptr);
        }
        else
        {
            const auto ok = insert_reallocate<op_growth_policy, M>(ptr, count, vx::forward<Args>(args)...);
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok.error());
            return iterator(ok.value());
        }
    }

    // Iterator based insertion with no runtime checks (only assert)
    template <typename op_growth_policy, construct_method M, typename... Args>
    iterator insert_no_overlap(const_iterator pos, size_type count, Args&&... args)
    {
        VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos);
        auto ptr = const_cast<pointer>(pos.ptr());

        const size_type available = m_data().capacity - m_data().size;
        if (count <= available)
        {
            ptr = insert_capacity<M>(ptr, count, vx::forward<Args>(args)...);
            return iterator(ptr);
        }
        else
        {
            const auto ok = insert_reallocate<op_growth_policy, M>(ptr, count, vx::forward<Args>(args)...);
            VX_VERIFY(ok);
            return iterator(ok.value());
        }
    }

    template <typename op_growth_policy, typename IT1, typename IT2>
    expected<iterator, error> insert_append_and_rotate(size_type off, IT1 first, IT2 last)
    {
        const size_type old_size = size();
        VX_RET_UNEXPECTED_ERR_IF(off > old_size, err::out_of_range);

        const auto ok = append_range<op_growth_policy>(first, last);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);

        if (off != old_size)
        {
            range::rotate(
                begin() + off,
                begin() + old_size,
                end());
        }

        return iterator(data() + off);
    }

public:

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, const T& value)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return emplace<op_growth_policy>(off, value);
    }

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, T&& value) noexcept
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return emplace<op_growth_policy>(off, vx::move(value));
    }

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, size_type count, const T& value)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return insert_checked<op_growth_policy, construct_method::fill_range>(off, count, value);
    }

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, std::initializer_list<T> init)
    {
        return insert_checked<op_growth_policy, construct_method::copy_range>(off, init.size(), init.begin());
    }

    template <typename op_growth_policy = growth_policy, typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    expected<iterator, error> insert(size_type off, IT first, IT last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first, last);

        if constexpr (traits::is_contiguous_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return insert_checked<op_growth_policy, construct_method::copy_range>(off, count, mem::to_address(first));
        }
        else if constexpr (traits::has_value_type_of<IT, T>::value && traits::is_forward_iterator<IT>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return insert_checked<op_growth_policy, construct_method::copy_range>(off, count, first);
        }
        else
        {
            return insert_append_and_rotate<op_growth_policy>(off, first, last);
        }
    }

    //=========================================================================
    // insert
    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, const T& value)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return emplace<op_growth_policy>(pos, value);
    }

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, T&& value) noexcept
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return emplace<op_growth_policy>(pos, vx::move(value));
    }

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, size_type count, const T& value)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return insert_no_overlap<op_growth_policy, construct_method::fill_range>(pos, count, value);
    }

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, std::initializer_list<T> init)
    {
        return insert_no_overlap<op_growth_policy, construct_method::copy_range>(pos, init.size(), init.begin());
    }

    template <typename op_growth_policy = growth_policy, typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    iterator insert(const_iterator pos, IT first, IT last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first, last);

        if constexpr (traits::is_contiguous_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return insert_no_overlap<op_growth_policy, construct_method::copy_range>(pos, count, mem::to_address(first));
        }
        else if constexpr (traits::has_value_type_of<IT, T>::value && traits::is_forward_iterator<IT>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return insert_no_overlap<op_growth_policy, construct_method::copy_range>(pos, count, first);
        }
        else
        {
            const size_type off = static_cast<size_type>(pos.ptr() - m_data().ptr);
            const auto ok = insert_append_and_rotate<op_growth_policy>(off, first, last);
            VX_VERIFY(ok);
            return ok.value();
        }
    }

    //=========================================================================
    // emplace
    //=========================================================================

private:

    // Slow path of emplace_back, kept out of line so the fast path stays small.
    // Depends only on the growth policy, so all argument types share one copy.
    template <typename op_growth_policy>
    VX_NO_INLINE success grow_for_append() noexcept
    {
        const size_type size = m_data().size;
        VX_RET_ERR_IF(size == max_size(), err::size_error);
        return reallocate(op_growth_policy::next_capacity(m_data().capacity, size + 1, max_size()));
    }

public:

    template <typename op_growth_policy = growth_policy, typename... Args>
    expected<iterator, error> emplace_back(Args&&... args)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_PACK(args...);

        auto& ptr = m_data().ptr;
        // Performance: work from a local copy of size and store size + 1 at the end.
        // Do not "simplify" this to ++m_data().size through a reference.
        //
        // The element write below goes through a T*, and MSVC does not reliably assume
        // that such a write leaves our size member alone. Updating the member in place
        // can force a reload from memory on every push, so each iteration of a push
        // loop waits on the previous one's store. With a local, the value can stay in a
        // register. Measured with MSVC on 1000 int pushes after reserve():
        // push_back went from about 2200 ns to 1140 ns.
        const size_type size = m_data().size;
        const auto& capacity = m_data().capacity;

        if VX_UNLIKELY (size == capacity)
        {
            const auto ok = grow_for_append<op_growth_policy>();
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        }

        pointer dst = ptr + size;
        mem::construct_in_place(dst, vx::forward<Args>(args)...);
        m_data().size = size + 1;

        return iterator(dst);
    }

    template <typename op_growth_policy = growth_policy, typename... Args>
    expected<iterator, error> emplace(size_type off, Args&&... args)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_PACK(args...);
        return insert_checked<op_growth_policy, construct_method::single>(off, 1, vx::forward<Args>(args)...);
    }

    template <typename op_growth_policy = growth_policy, typename... Args>
    iterator emplace(const_iterator pos, Args&&... args)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_PACK(args...);
        return insert_no_overlap<op_growth_policy, construct_method::single>(pos, 1, vx::forward<Args>(args)...);
    }

    //=========================================================================
    // push back
    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> push_back(const T& value)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return emplace_back<op_growth_policy>(value);
    }

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> push_back(T&& value) noexcept
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        return emplace_back<op_growth_policy>(vx::move(value));
    }

    //=========================================================================
    // erase
    //=========================================================================

private:

    pointer erase_n(pointer pos, size_type count)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        if (count == 0)
        {
            return pos;
        }

        const size_type off = static_cast<size_type>(pos - ptr);
        const size_type tail_count = size - off - count;
        const size_type new_size = size - count;

        // must move because ranges may overlap
        range::move(pos, pos + count, tail_count);
        range::destroy(ptr + new_size, count);

        size = new_size;
        return pos;
    }

public:

    expected<iterator, error> erase(size_type off)
    {
        VX_RET_UNEXPECTED_ERR_IF(off >= size(), err::out_of_range);
        auto ptr = m_data().ptr + off;
        ptr = erase_n(ptr, 1);
        return iterator(ptr);
    }

    expected<iterator, error> erase(size_type off, size_type count)
    {
        VX_RET_UNEXPECTED_ERR_IF(off > size() || count > size() - off, err::out_of_range);
        auto ptr = m_data().ptr + off;
        ptr = erase_n(ptr, count);
        return iterator(ptr);
    }

    iterator erase(const_iterator pos)
    {
        VX_DETAIL_ASSERT_CONTIG_ERASABLE_POSITION(pos);
        auto ptr = const_cast<pointer>(pos.ptr());
        ptr = erase_n(ptr, 1);
        return iterator(ptr);
    }

    iterator erase(const_iterator first, const_iterator last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);

        auto ptr = const_cast<pointer>(first.ptr());
        const size_type count = static_cast<size_type>(last.ptr() - first.ptr());
        ptr = erase_n(ptr, count);
        return iterator(ptr);
    }

    //=========================================================================

    void pop_back()
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        if (size > 0)
        {
            --size;
            mem::destroy_in_place(ptr + size);
        }
    }

public:

    //=========================================================================
    // precondition ops
    //
    // These skip runtime checks. Preconditions are only asserted.
    //=========================================================================

    //=========================================================================

    iterator append_assume_capacity(const_pointer src, size_type count)
    {
        auto& d = m_data();
        VX_ASSERT(count <= d.capacity - d.size);
        pointer dst = d.ptr + d.size;
        range::copy_uninitialized(dst, src, count);
        d.size += count;
        return iterator(dst);
    }

    //=========================================================================

    // requires: size() < capacity()
    template <typename... Args>
    iterator emplace_back_assume_capacity(Args&&... args)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_PACK(args...);
        auto& d = m_data();
        // Local copy of size on purpose, see emplace_back.
        // MSVC, 1000 int pushes: about 1420 ns -> 570 ns.
        const size_type size = d.size;
        VX_ASSERT(size < d.capacity);

        pointer dst = d.ptr + size;
        mem::construct_in_place(dst, vx::forward<Args>(args)...);
        d.size = size + 1;
        return iterator(dst);
    }

    // requires: size() < capacity()
    void push_back_assume_capacity(const T& value)
    {
        emplace_back_assume_capacity(value);
    }

    void push_back_assume_capacity(T&& value) noexcept
    {
        emplace_back_assume_capacity(vx::move(value));
    }

    //=========================================================================

    // requires: off <= size() && size() < capacity()
    iterator insert_assume_capacity(size_type off, const T& value)
    {
        VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value);
        auto& d = m_data();
        VX_ASSERT(off <= d.size);
        VX_ASSERT(d.size < d.capacity);

        if (off == d.size)
        {
            return emplace_back_assume_capacity(value);
        }

        pointer pos = insert_capacity<construct_method::single>(d.ptr + off, 1, value);
        return iterator(pos);
    }

    //=========================================================================

    // requires: off < size(). Does not preserve order.
    void erase_unordered_assume_in_range(size_type off)
    {
        auto& d = m_data();
        VX_ASSERT(off < d.size);
        pointer last = d.ptr + d.size - 1;
        if (d.ptr + off != last) // avoid self-move-assignment
        {
            d.ptr[off] = vx::move(*last);
        }
        --d.size;
        mem::destroy_in_place(last);
    }

    // requires: !empty()
    void pop_back_assume_nonempty() noexcept
    {
        auto& d = m_data();
        VX_ASSERT(d.size > 0);
        --d.size;
        mem::destroy_in_place(d.ptr + d.size);
    }

    //=========================================================================

    // requires: new_size <= capacity(); every slot in [0, new_size) holds a
    // live object, and any slots dropped from the end were already destroyed.
    void set_size_assume_constructed(size_type new_size) noexcept
    {
        auto& d = m_data();
        VX_ASSERT(new_size <= d.capacity);
        d.size = new_size;
    }

    //=========================================================================

    // The caller guarantees that ptr came from an
    // allocator equal to this basic_vector's, that it holds exactly `count` live
    // objects, that it was allocated with exactly `count` slots, and that
    // ptr != data().
    success acquire(pointer ptr, size_type count) noexcept
    {
        VX_RET_ERR_IF(count > max_size(), err::size_error);
        destroy_range();

        auto& d = m_data();
        d.ptr = ptr;
        d.size = count;
        d.capacity = count;

        return success{};
    }

    // The caller takes ownership of the buffer
    // and must destroy and deallocate it using the correct size and capacity.
    pointer release() noexcept
    {
        return m_data().release().ptr;
    }
};

//=========================================================================
// swap
//=========================================================================

template <typename T, typename Allocator>
void swap(basic_vector<T, Allocator>& a, basic_vector<T, Allocator>& b) noexcept
{
    a.swap(b);
}

//=========================================================================
// comparison
//=========================================================================

template <typename T, typename Allocator>
bool operator==(const basic_vector<T, Allocator>& lhs, const basic_vector<T, Allocator>& rhs)
{
    return range::equal(lhs.data(), lhs.size(), rhs.data(), rhs.size());
}

template <typename T, typename Allocator>
bool operator!=(const basic_vector<T, Allocator>& lhs, const basic_vector<T, Allocator>& rhs)
{
    return !(lhs == rhs);
}

template <typename T, typename Allocator>
bool operator<(const basic_vector<T, Allocator>& lhs, const basic_vector<T, Allocator>& rhs)
{
    return range::compare(lhs.data(), lhs.size(), rhs.data(), rhs.size()) < 0;
}

template <typename T, typename Allocator>
bool operator>(const basic_vector<T, Allocator>& lhs, const basic_vector<T, Allocator>& rhs)
{
    return (rhs < lhs);
}

template <typename T, typename Allocator>
bool operator<=(const basic_vector<T, Allocator>& lhs, const basic_vector<T, Allocator>& rhs)
{
    return !(rhs < lhs);
}

template <typename T, typename Allocator>
bool operator>=(const basic_vector<T, Allocator>& lhs, const basic_vector<T, Allocator>& rhs)
{
    return !(lhs < rhs);
}

} // namespace vx
