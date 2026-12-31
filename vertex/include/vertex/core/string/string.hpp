#pragma once

#include "vertex/core/algorithm/lifetime.hpp"
#include "vertex/core/container/_common/compressed_pair.hpp"
#include "vertex/core/container/_common/dynamic_array_base.hpp"
#include "vertex/core/container/growth_policy.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"
#include "vertex/core/error/return_macros.hpp"
#include "vertex/core/error/verify.hpp"
#include "vertex/core/initializer_list.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/limits.hpp"
#include "vertex/core/memory/allocator_traits.hpp"
#include "vertex/core/memory/default_allocator.hpp"
#include "vertex/core/string/_common/str_bounds.hpp"
#include "vertex/core/string/_common/char_ranges.hpp"
#include "vertex/core/string/_common/str_common.hpp"
#include "vertex/core/string/_common/str_operators.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/search.hpp"
#include "vertex/core/string/string_compare.hpp"
#include "vertex/core/string/string_view.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/is_trivially_copyable.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_pointer.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace str {

template <typename T, typename Allocator>
class basic_string
{
    //=========================================================================
    // member types
    //=========================================================================

private:

    static_assert(traits::is_character<T>::value, "T must be character type");
    static_assert(
        (traits::is_same<T, typename Allocator::value_type>::value),
        "Allocator value type must match T");

    template <typename S>
    struct is_compatible_string
    {
        static constexpr bool value = traits::is_string_view<S>::value && traits::is_string_of<S, T>::value;
    };

    template <typename Allocator2>
    struct is_compatible_string<basic_string<T, Allocator2>> : traits::true_type
    {};

    template <size_t N>
    struct is_compatible_string<basic_static_string<T, N>> : traits::true_type
    {};

    using data_type = vx::detail::dynamic_array_data<T, str::size_type>;

    // growth is a single reallocate call: no copy loop, no separate free
    static constexpr bool use_reallocate =
        traits::is_trivially_copyable<T>::value && mem::allocator_can_reallocate<Allocator>::value;

    template <typename IT, typename U>
    struct is_pointer_to
    {
        static constexpr bool value = traits::is_pointer<IT>::value &&
            traits::is_same<typename traits::remove_cv<typename traits::remove_pointer<IT>::type>::type, U>::value;
    };

public:


    using allocator_type = Allocator;
    // Grows by 1.5x, but the first heap block is never tiny. Starting at 1 costs
    // about seven extra allocations on the way to 1000 characters.
    // reserve, resize and the constructors still allocate exactly what they are asked.
    struct growth_policy
    {
        template <typename ST>
        static ST next_capacity(ST current_capacity, ST required_capacity, ST max_capacity) noexcept
        {
            constexpr ST min_capacity = static_cast<ST>(32 / sizeof(T) > 1 ? 32 / sizeof(T) - 1 : 1);
            const ST grown = ratio_growth_policy<3, 2>::next_capacity(current_capacity, required_capacity, max_capacity);
            return (grown < min_capacity && min_capacity <= max_capacity) ? min_capacity : grown;
        }
    };

    using value_type = typename data_type::value_type;
    using pointer = typename data_type::pointer;
    using const_pointer = typename data_type::const_pointer;
    using reference = typename data_type::reference;
    using const_reference = typename data_type::const_reference;
    using size_type = typename data_type::size_type;
    using difference_type = typename data_type::difference_type;

    using iterator = vx::detail::pointer_iterator<basic_string, T>;
    using const_iterator = vx::detail::pointer_iterator<basic_string, const T>;
    using reverse_iterator = vx::detail::reverse_pointer_iterator<iterator>;
    using const_reverse_iterator = vx::detail::reverse_pointer_iterator<const_iterator>;

    static constexpr size_type npos = str::npos;

private:

    // holds the allocator alongside the buffer_type; empty-base-optimized when
    // allocator_type is stateless, so sizeof(basic_string) is unaffected in that case
    vx::detail::compressed_pair<allocator_type, data_type> m_storage;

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

private:

    //=========================================================================
    // allocation helpers
    //=========================================================================

    template <typename IT>
    static void copy_range(T* dst, IT first, IT last) noexcept
    {
        for (; first != last; ++first, ++dst)
        {
            *dst = *first;
        }
    }

    static void destroy_size(T* ptr, size_type size)
    {
        range::destroy(ptr, size + 1);
    }

    // no longer static: freeing memory requires the instance's allocator
    void deallocate_capacity(T* ptr, size_type capacity)
    {
        m_allocator().deallocate(ptr, capacity + 1);
    }

    // does not reassign static buffer, only call if you are about to assign a new pointer
    void destroy_and_deallocate(T* ptr, size_type size, size_type capacity)
    {
        if (capacity != 0)
        {
            destroy_size(ptr, size);
            deallocate_capacity(ptr, capacity);
        }
    }

    void destroy_range()
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        if (capacity != 0)
        {
            range::destroy(ptr, size + 1);
            m_allocator().deallocate(ptr, capacity + 1); // +1 for null terminator slot
        }

        construct_empty();
    }

    //=========================================================================
    // constructor helpers
    //=========================================================================

    enum class construct_method
    {
        from_char,
        from_char_count,
        from_pointer,
        from_string,
        from_iterator_range
    };

    bool is_static_buffer() const noexcept
    {
        return m_data().capacity == 0;
    }

    void assign_empty_ptr() noexcept
    {
        m_data().ptr = const_cast<pointer>(detail::empty_string<T>());
    }

    void construct_empty() noexcept
    {
        assign_empty_ptr();
        m_data().size = 0;
        m_data().capacity = 0;
    }

    template <construct_method M, typename... Args>
    success construct_n(size_type count, Args&&... args)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        construct_empty();
        if (count == 0)
        {
            return success{};
        }

        VX_RET_ERR_IF(count > max_size(), err::size_error);

        const size_type alloc_count = count + 1;
        auto new_ptr = m_allocator().allocate(alloc_count);
        VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

        ptr = new_ptr;
        size = count;
        capacity = count;

        range::construct(ptr, alloc_count);

        if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(ptr, count, vx::forward<Args>(args)...);
            ptr[count] = T();
        }
        else if constexpr (M == construct_method::from_pointer)
        {
            detail::copy_chars(ptr, vx::forward<Args>(args)..., count);
            ptr[count] = T();
        }
        else if constexpr (M == construct_method::from_string)
        {
            detail::copy_chars(ptr, vx::forward<Args>(args)..., alloc_count);
        }
        else // VX_IF_CONSTEXPR(M == construct_method::from_iterator_range)
        {
            static_assert(M == construct_method::from_iterator_range, "invalid tag");

            copy_range(ptr, vx::forward<Args>(args)...);
            ptr[count] = T();
        }

        return success{};
    }

    template <typename IT>
    success construct_from_range(IT first, IT last)
    {
        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            return construct_n<construct_method::from_pointer>(static_cast<size_type>(vx::distance(first, last)), first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            return construct_n<construct_method::from_pointer>(static_cast<size_type>(vx::distance(first, last)), first);
        }
        else if constexpr (traits::is_forward_iterator<IT>::value)
        {
            return construct_n<construct_method::from_iterator_range>(static_cast<size_type>(vx::distance(first, last)), first, last);
        }
        else
        {
            // single pass: measuring the range would consume it, so append as we read
            construct_empty();

            for (; first != last; ++first)
            {
                const auto ok = push_back(*first);
                if (!ok)
                {
                    return ok;
                }
            }

            return success{};
        }
    }

    struct uninitialized_tag
    {};

    basic_string(uninitialized_tag, const allocator_type& alloc) noexcept
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {}

public:

    //=========================================================================
    // constructors
    //=========================================================================

    basic_string(decltype(nullptr)) = delete;

    basic_string()
        : m_storage(vx::detail::zero_then_variadic_args_tag{})
    {
        construct_empty();
    }

    explicit basic_string(const allocator_type& alloc)
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        construct_empty();
    }

    basic_string(const basic_string& other)
        : m_storage(vx::detail::one_then_variadic_args_tag{}, other.m_allocator())
    {
        const auto ok = construct_n<construct_method::from_string>(other.size(), other.data());
        VX_VERIFY(ok);
    }

    // copy with an explicitly supplied allocator
    basic_string(const basic_string& other, const allocator_type& alloc)
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        const auto ok = construct_n<construct_method::from_string>(other.size(), other.data());
        VX_VERIFY(ok);
    }

    // move takes over the source's allocator along with its buffer_type, since
    // the buffer_type must always be freed by the allocator that produced it
    basic_string(basic_string&& other) noexcept
        : m_storage(vx::detail::one_then_variadic_args_tag{}, vx::move(other.m_allocator()))
    {
        m_data().acquire(other.m_data());
        other.assign_empty_ptr();
    }

    basic_string(basic_string&& other, const allocator_type& alloc) noexcept
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        VX_VERIFY(mem::allocator_traits<allocator_type>::equal(alloc, other.m_allocator()));
        m_data().acquire(other.m_data());
        other.assign_empty_ptr();
    }

    //=========================================================================

    basic_string(const basic_string& other, size_type off, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        if (!detail::check_offset(other.size(), off))
        {
            construct_empty();
            return;
        }

        const auto ok = construct_n<construct_method::from_pointer>(other.size() - off, other.data() + off);
        VX_VERIFY(ok);
    }

    basic_string(const basic_string& other, size_type off, size_type count, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        if (!detail::check_offset(other.size(), off))
        {
            construct_empty();
            return;
        }

        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        const auto ok = construct_n<construct_method::from_pointer>(count, other.data() + off);
        VX_VERIFY(ok);
    }

    //=========================================================================

    basic_string(size_type count, const T value, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        const auto ok = construct_n<construct_method::from_char_count>(count, value);
        VX_VERIFY(ok);
    }

    //=========================================================================

    basic_string(const T* const ptr, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        const size_type count = static_cast<size_type>(str::length(ptr));
        const auto ok = construct_n<construct_method::from_pointer>(count, ptr);
        VX_VERIFY(ok);
    }

    basic_string(const T* const ptr, size_type count, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        const auto ok = construct_n<construct_method::from_pointer>(count, ptr);
        VX_VERIFY(ok);
    }

    //=========================================================================

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    basic_string(IT first, IT last, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

        const auto ok = construct_from_range(first, last);
        VX_VERIFY(ok);
    }

    //=========================================================================

    basic_string(std::initializer_list<T> init, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        const size_type count = static_cast<size_type>(init.size());
        const auto ok = construct_n<construct_method::from_pointer>(count, init.begin());
        VX_VERIFY(ok);
    }

    //=========================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    basic_string(const S& other, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        const size_type count = static_cast<size_type>(other.size());
        const auto ok = construct_n<construct_method::from_pointer>(count, other.data());
        VX_VERIFY(ok);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    basic_string(const S& other, size_type off, size_type count = npos, const allocator_type& alloc = allocator_type())
        : m_storage(vx::detail::one_then_variadic_args_tag{}, alloc)
    {
        if (!detail::check_offset(other.size(), off))
        {
            construct_empty();
            return;
        }

        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        const auto ok = construct_n<construct_method::from_pointer>(count, other.data() + off);
        VX_VERIFY(ok);
    }

    //=========================================================================
    // fallible construction
    //=========================================================================

    static expected<basic_string, error> create(decltype(nullptr)) = delete;

    static expected<basic_string, error> create(const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);
        s.construct_empty();
        return s;
    }

    static expected<basic_string, error> create(const basic_string& other, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);
        const auto ok = s.template construct_n<construct_method::from_string>(other.size(), other.data());
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    static expected<basic_string, error> create(basic_string&& other) noexcept
    {
        basic_string s(vx::move(other));
        return s;
    }

    static expected<basic_string, error> create(basic_string&& other, const allocator_type& alloc) noexcept
    {
        basic_string s(vx::move(other), alloc);
        return s;
    }

    //=========================================================================

    static expected<basic_string, error> create(const basic_string& other, size_type off, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);

        if (!detail::check_offset(other.size(), off))
        {
            s.construct_empty();
            return s;
        }

        const auto ok = s.template construct_n<construct_method::from_pointer>(other.size() - off, other.data() + off);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    static expected<basic_string, error> create(const basic_string& other, size_type off, size_type count, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);

        if (!detail::check_offset(other.size(), off))
        {
            s.construct_empty();
            return s;
        }

        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        const auto ok = s.template construct_n<construct_method::from_pointer>(count, other.data() + off);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    //=========================================================================

    static expected<basic_string, error> create(size_type count, const T value, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);
        const auto ok = s.template construct_n<construct_method::from_char_count>(count, value);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    //=========================================================================

    static expected<basic_string, error> create(const T* const ptr, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);

        const size_type count = static_cast<size_type>(str::length(ptr));
        const auto ok = s.template construct_n<construct_method::from_pointer>(count, ptr);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    static expected<basic_string, error> create(const T* const ptr, size_type count, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);
        const auto ok = s.template construct_n<construct_method::from_pointer>(count, ptr);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    //=========================================================================

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    static expected<basic_string, error> create(IT first, IT last, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);
        const auto ok = s.construct_from_range(first, last);

        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    //=========================================================================

    static expected<basic_string, error> create(std::initializer_list<T> init, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);
        const size_type count = static_cast<size_type>(init.size());
        const auto ok = s.template construct_n<construct_method::from_pointer>(count, init.begin());
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    //=========================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    static expected<basic_string, error> create(const S& other, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);
        const size_type count = static_cast<size_type>(other.size());
        const auto ok = s.template construct_n<construct_method::from_pointer>(count, other.data());
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    static expected<basic_string, error> create(const S& other, size_type off, size_type count = npos, const allocator_type& alloc = allocator_type())
    {
        basic_string s(uninitialized_tag{}, alloc);
        if (!detail::check_offset(other.size(), off))
        {
            s.construct_empty();
            return s;
        }

        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        const auto ok = s.template construct_n<construct_method::from_pointer>(count, other.data() + off);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        return s;
    }

public:

    //=========================================================================
    // destructor
    //=========================================================================

    ~basic_string()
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

    //=========================================================================
    // operators
    //=========================================================================

    operator basic_string_view<T>() const noexcept
    {
        return basic_string_view<T>(data(), size());
    }

    operator basic_cstring_view<T>() const noexcept
    {
        return basic_cstring_view<T>(*this);
    }

private:

    //=========================================================================
    // assignment helpers
    //=========================================================================

    template <construct_method M, typename... Args>
    success assign_from_grow(const size_type count, Args&&... args)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        VX_RET_ERR_IF(count > max_size(), err::size_error);
        pointer new_ptr = m_allocator().allocate(count + 1);
        VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

        range::construct(new_ptr, count + 1);

        if constexpr (M == construct_method::from_char)
        {
            *new_ptr = T(vx::forward<Args>(args)...);
            new_ptr[count] = T();
        }
        else if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(new_ptr, count, vx::forward<Args>(args)...);
            new_ptr[count] = T();
        }
        else if constexpr (M == construct_method::from_pointer)
        {
            detail::copy_chars(new_ptr, vx::forward<Args>(args)..., count);
            new_ptr[count] = T();
        }
        else if constexpr (M == construct_method::from_string)
        {
            detail::copy_chars(new_ptr, vx::forward<Args>(args)..., count + 1);
        }
        else
        {
            static_assert(M == construct_method::from_iterator_range, "invalid tag");
            copy_range(new_ptr, vx::forward<Args>(args)...);
            new_ptr[count] = T();
        }

        destroy_and_deallocate(ptr, size, capacity);

        ptr = new_ptr;
        capacity = count;
        size = count;
        return success{};
    }

    // Requires count <= capacity — callers must ensure this
    // Unsafe = true means the caller guarantees the source does not alias
    // *this's storage, so the copy can use memcpy-style primitives and the
    // stale tail may be destroyed before writing new data.
    template <construct_method M, bool Unsafe, typename... Args>
    void assign_from_reuse(const size_type count, Args&&... args)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        VX_ASSERT(count <= m_data().capacity);

        if (is_static_buffer())
        {
            VX_ASSERT(count == 0);
            return;
        }

        if (count > size)
        {
            range::construct(ptr + size + 1, count - size);
        }
        else if constexpr (Unsafe)
        {
            // Nothing can alias the stale tail here, so it's safe to
            // destroy it before the write.
            if (count < size)
            {
                range::destroy(ptr + count + 1, size - count);
            }
        }

        if constexpr (M == construct_method::from_char)
        {
            *ptr = T(vx::forward<Args>(args)...);
            ptr[count] = T();
        }
        else if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(ptr, count, vx::forward<Args>(args)...);
            ptr[count] = T();
        }
        else if constexpr (M == construct_method::from_pointer)
        {
            if constexpr (Unsafe)
            {
                detail::copy_chars(ptr, vx::forward<Args>(args)..., count);
            }
            else
            {
                detail::move_chars(ptr, vx::forward<Args>(args)..., count);
            }

            ptr[count] = T();
        }
        else if constexpr (M == construct_method::from_string)
        {
            if constexpr (Unsafe)
            {
                detail::copy_chars(ptr, vx::forward<Args>(args)..., count + 1);
            }
            else
            {
                detail::move_chars(ptr, vx::forward<Args>(args)..., count);
                ptr[count] = T();
            }
        }
        else
        {
            static_assert(M == construct_method::from_iterator_range, "invalid tag");
            copy_range(ptr, vx::forward<Args>(args)...);
            ptr[count] = T();
        }

        if constexpr (!Unsafe)
        {
            // Source may have aliased the tail; only safe to destroy now
            // that it's been fully consumed by the write above.
            if (count < size)
            {
                range::destroy(ptr + count + 1, size - count);
            }
        }

        size = count;
    }

    //=========================================================================
    // the four low-level entry points
    //=========================================================================

    // checked + safe (may overlap)
    template <construct_method M, typename... Args>
    success assign_from(const size_type count, Args&&... args)
    {
        if (count > m_data().capacity)
        {
            return assign_from_grow<M>(count, vx::forward<Args>(args)...);
        }

        assign_from_reuse<M, false>(count, vx::forward<Args>(args)...);
        return success{};
    }

    // checked, no overlap
    template <construct_method M, typename... Args>
    success assign_from_assume_no_alias(const size_type count, Args&&... args)
    {
        if (count > m_data().capacity)
        {
            return assign_from_grow<M>(count, vx::forward<Args>(args)...);
        }

        assign_from_reuse<M, true>(count, vx::forward<Args>(args)...);
        return success{};
    }

    // unchecked + safe (may overlap; caller guarantees count <= capacity)
    template <construct_method M, typename... Args>
    void assign_from_assume_capacity(const size_type count, Args&&... args)
    {
        assign_from_reuse<M, false>(count, vx::forward<Args>(args)...);
    }

    // unchecked, no overlap (caller guarantees count <= capacity)
    template <construct_method M, typename... Args>
    void assign_from_assume_capacity_no_alias(const size_type count, Args&&... args)
    {
        assign_from_reuse<M, true>(count, vx::forward<Args>(args)...);
    }

public:

    //=========================================================================
    // assignment operators
    //=========================================================================

    basic_string& operator=(const basic_string& other)
    {
        if (this == &other)
        {
            return *this;
        }

        const auto ok = assign_from<construct_method::from_string>(other.size(), other.data());
        VX_VERIFY(ok);
        return *this;
    }

    basic_string& operator=(basic_string&& other) noexcept
    {
        if (this == &other)
        {
            return *this;
        }

        destroy_range();
        m_allocator() = vx::move(other.m_allocator());
        m_data().acquire(other.m_data());
        other.assign_empty_ptr();

        return *this;
    }

    basic_string& operator=(const T c)
    {
        const auto ok = assign_from<construct_method::from_char>(1, c);
        VX_VERIFY(ok);
        return *this;
    }

    basic_string& operator=(const T* const ptr)
    {
        const size_type count = static_cast<size_type>(str::length(ptr));
        const auto ok = assign_from<construct_method::from_pointer>(count, ptr);
        VX_VERIFY(ok);
        return *this;
    }

    basic_string& operator=(std::initializer_list<T> init)
    {
        const size_type count = static_cast<size_type>(init.size());
        const auto ok = assign_from<construct_method::from_pointer>(count, init.begin());
        VX_VERIFY(ok);
        return *this;
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    basic_string& operator=(const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        const auto ok = assign_from<construct_method::from_pointer>(count, other.data());
        VX_VERIFY(ok);
        return *this;
    }

    //=========================================================================
    // assign
    //=========================================================================

    success assign(const basic_string& other)
    {
        if (this == &other)
        {
            return success{};
        }
        return assign_from<construct_method::from_string>(other.size(), other.data());
    }

    //=========================================================================

    success assign(basic_string&& other) noexcept
    {
        operator=(vx::move(other));
        return success{};
    }

    //=========================================================================

    success assign(const basic_string& other, size_type off, size_type count = npos)
    {
        VX_RET_ERR_IF(!detail::check_offset(other.size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        return assign_from<construct_method::from_pointer>(count, other.data() + off);
    }

    //=========================================================================

    success assign(const T c)
    {
        return assign_from<construct_method::from_char>(1, c);
    }

    //=========================================================================

    success assign(const size_type count, const T c)
    {
        return assign_from<construct_method::from_char_count>(count, c);
    }

    //=========================================================================

    success assign(const T* const ptr)
    {
        const size_type count = static_cast<size_type>(str::length(ptr));
        return assign_from<construct_method::from_pointer>(count, ptr);
    }

    //=========================================================================

    success assign(const T* const ptr, size_type count)
    {
        return assign_from<construct_method::from_pointer>(count, ptr);
    }

    //=========================================================================

    success assign(std::initializer_list<T> init)
    {
        const size_type count = static_cast<size_type>(init.size());
        return assign_from<construct_method::from_pointer>(count, init.begin());
    }

    //=========================================================================

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success assign(IT first, IT last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return assign_from<construct_method::from_pointer>(count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return assign_from<construct_method::from_pointer>(count, first);
        }
        else
        {
            const basic_string tmp(first, last, get_allocator());
            return assign_from<construct_method::from_pointer>(tmp.size(), tmp.data());
        }
    }

    //=========================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success assign(const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        return assign_from<construct_method::from_pointer>(count, other.data());
    }

    //=========================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success assign(const S& other, size_type off, size_type count = npos)
    {
        VX_RET_ERR_IF(!detail::check_offset(other.size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        return assign_from<construct_method::from_pointer>(count, other.data() + off);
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

    T* data() noexcept
    {
        return m_data().ptr;
    }

    const T* data() const noexcept
    {
        return m_data().ptr;
    }

    T& operator[](size_type i) noexcept
    {
        VX_ASSERT(i < m_data().size);
        return m_data().ptr[i];
    }

    const T& operator[](size_type i) const noexcept
    {
        VX_ASSERT(i < m_data().size);
        return m_data().ptr[i];
    }

    expected<T&, error> at(size_type i) noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= m_data().size, err::out_of_range);
        return operator[](i);
    }

    expected<const T&, error> at(size_type i) const noexcept
    {
        VX_RET_UNEXPECTED_ERR_IF(i >= m_data().size, err::out_of_range);
        return operator[](i);
    }

    const T* c_str() const noexcept
    {
        return m_data().ptr;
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

private:

    //=========================================================================
    // append helpers
    //=========================================================================

    template <construct_method M, typename... Args>
    void append_capacity(size_type count, Args&&... args)
    {
        if (count == 0)
        {
            return;
        }

        // local copies, so the writes below do not force the members to be re-read
        const size_type size = m_data().size;
        T* const dst = m_data().ptr + size;
        m_data().size = size + count;

        range::construct(dst + 1, count);

        if constexpr (M == construct_method::from_char)
        {
            *dst = T(vx::forward<Args>(args)...);
        }
        else if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(dst, count, vx::forward<Args>(args)...);
        }
        else if constexpr (M == construct_method::from_pointer)
        {
            detail::move_chars(dst, vx::forward<Args>(args)..., count);
        }
        else // if constexpr (M == construct_method::from_iterator_range)
        {
            static_assert(M == construct_method::from_iterator_range, "invalid tag");
            copy_range(dst, vx::forward<Args>(args)...);
        }

        dst[count] = T();
    }

    // Changes the capacity and keeps the contents. new_capacity must be at least
    // size() and not zero. On failure the string is unchanged.
    success reallocate_buffer(size_type new_capacity) noexcept
    {
        auto& d = m_data();
        VX_ASSERT(new_capacity != 0 && new_capacity >= d.size);

        if constexpr (use_reallocate)
        {
            // the shared empty buffer is not ours to reallocate
            const bool owned = !is_static_buffer();
            pointer new_ptr = m_allocator().reallocate(owned ? d.ptr : nullptr, owned ? d.capacity + 1 : 0, new_capacity + 1);
            VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

            if (!owned)
            {
                new_ptr[0] = T();
            }

            d.ptr = new_ptr;
        }
        else
        {
            pointer new_ptr = m_allocator().allocate(new_capacity + 1);
            VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

            range::construct(new_ptr, new_capacity + 1);
            detail::copy_chars(new_ptr, d.ptr, d.size + 1);
            destroy_and_deallocate(d.ptr, d.size, d.capacity);
            d.ptr = new_ptr;
        }

        d.capacity = new_capacity;
        return success{};
    }

    template <typename op_growth_policy, construct_method M, typename... Args>
    success append_reallocate(size_type count, Args&&... args)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        VX_RET_ERR_IF(count > max_size() - size, err::size_error);
        const size_type new_size = size + count;
        const size_type new_capacity = op_growth_policy::next_capacity(capacity, new_size, max_size());
        VX_ASSERT(new_capacity > capacity);

        if constexpr (use_reallocate)
        {
            const T* const old_ptr = ptr;
            const size_type old_size = size;

            const auto ok = reallocate_buffer(new_capacity);
            if (!ok)
            {
                return ok;
            }

            // the source may have pointed into the buffer that just moved
            const auto rebase = [&](auto arg) noexcept
            {
                if constexpr (traits::is_pointer<decltype(arg)>::value)
                {
                    const bool inside = arg >= old_ptr && arg <= old_ptr + old_size;
                    return inside ? static_cast<decltype(arg)>(m_data().ptr + (arg - old_ptr)) : arg;
                }
                else
                {
                    return arg;
                }
            };

            append_capacity<M>(count, rebase(args)...);
            return success{};
        }

        pointer new_ptr = m_allocator().allocate(new_capacity + 1);
        VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

        range::construct(new_ptr, new_size + 1);

        // copy prefix [ptr, ptr + size) to [new_ptr, ...), then construct suffix [ptr + size, ...)
        detail::copy_chars(new_ptr, ptr, size);

        if constexpr (M == construct_method::from_char)
        {
            new_ptr[size] = T(vx::forward<Args>(args)...);
        }
        else if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(new_ptr + size, count, vx::forward<Args>(args)...);
        }
        else if constexpr (M == construct_method::from_pointer)
        {
            detail::copy_chars(new_ptr + size, vx::forward<Args>(args)..., count);
        }
        else // if constexpr (M == construct_method::from_iterator_range)
        {
            static_assert(M == construct_method::from_iterator_range, "invalid tag");
            copy_range(new_ptr + size, vx::forward<Args>(args)...);
        }

        new_ptr[new_size] = T();

        // destroy original range
        destroy_and_deallocate(ptr, size, capacity);

        ptr = new_ptr;
        size = new_size;
        capacity = new_capacity;

        return success{};
    }

    template <typename op_growth_policy, construct_method M, typename... Args>
    success append_n(const size_type count, Args&&... args)
    {
        const size_type available = m_data().capacity - m_data().size;

        if (count <= available)
        {
            append_capacity<M>(count, vx::forward<Args>(args)...);
            return success{};
        }
        else
        {
            return append_reallocate<op_growth_policy, M>(count, vx::forward<Args>(args)...);
        }
    }

    template <construct_method M, typename... Args>
    void append_n_assume_capacity(const size_type count, Args&&... args)
    {
        VX_ASSERT(count <= m_data().capacity - m_data().size);
        append_capacity<M>(count, vx::forward<Args>(args)...);
    }

public:

    //=========================================================================
    // append
    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    success append(const basic_string& other)
    {
        return append_n<op_growth_policy, construct_method::from_pointer>(other.size(), other.data());
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    success append(const basic_string& other, size_type off, size_type count = npos)
    {
        VX_RET_ERR_IF(!detail::check_offset(other.size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        return append_n<op_growth_policy, construct_method::from_pointer>(count, other.data() + off);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    success append(const T c)
    {
        return append_n<op_growth_policy, construct_method::from_char>(1, c);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    success append(size_type count, const T c)
    {
        return append_n<op_growth_policy, construct_method::from_char_count>(count, c);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    success append(const T* const s)
    {
        const size_type count = static_cast<size_type>(str::length(s));
        return append_n<op_growth_policy, construct_method::from_pointer>(count, s);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    success append(const T* const s, const size_type count)
    {
        return append_n<op_growth_policy, construct_method::from_pointer>(count, s);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    success append(std::initializer_list<T> init)
    {
        const size_type count = static_cast<size_type>(init.size());
        return append_n<op_growth_policy, construct_method::from_pointer>(count, init.begin());
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy, typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success append(IT first, IT last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return append_n<op_growth_policy, construct_method::from_pointer>(count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return append_n<op_growth_policy, construct_method::from_pointer>(count, first);
        }
        else
        {
            const basic_string tmp(first, last, get_allocator());
            return append_n<op_growth_policy, construct_method::from_pointer>(tmp.size(), tmp.data());
        }
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy, typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success append(const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        return append_n<op_growth_policy, construct_method::from_pointer>(count, other.data());
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy, typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success append(const S& other, size_type off, size_type count = npos)
    {
        VX_RET_ERR_IF(!detail::check_offset(other.size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        return append_n<op_growth_policy, construct_method::from_pointer>(count, other.data() + off);
    }

    //=========================================================================

    basic_string& operator+=(const basic_string& other)
    {
        const auto ok = append(other);
        VX_VERIFY(ok);
        return *this;
    }

    basic_string& operator+=(const T c)
    {
        const auto ok = append(c);
        VX_VERIFY(ok);
        return *this;
    }

    basic_string& operator+=(const T* const s)
    {
        const auto ok = append(s);
        VX_VERIFY(ok);
        return *this;
    }

    basic_string& operator+=(std::initializer_list<T> init)
    {
        const auto ok = append(init);
        VX_VERIFY(ok);
        return *this;
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    basic_string& operator+=(const S& other)
    {
        const auto ok = append(other);
        VX_VERIFY(ok);
        return *this;
    }

private:

    //=========================================================================
    // insert helpers
    //=========================================================================

    void insert_shift_tail(T* pos, size_type count)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        const pointer back = ptr + size;
        range::construct(back + 1, count);

        const size_type tail_count = static_cast<size_type>(back - pos) + 1;
        detail::move_chars(pos + count, pos, tail_count);

        size += count;
    }

    template <construct_method M, typename... Args>
    T* insert_capacity_no_alias(T* pos, size_type count, Args&&... args)
    {
        insert_shift_tail(pos, count);

        if constexpr (M == construct_method::from_char)
        {
            *pos = T(vx::forward<Args>(args)...);
        }
        else if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(pos, count, vx::forward<Args>(args)...);
        }
        else
        {
            static_assert(M == construct_method::from_pointer, "invalid tag");
            detail::copy_chars(pos, vx::forward<Args>(args)..., count);
        }

        return pos;
    }

    T* insert_capacity_pointer_safe(T* pos, size_type count, const T* src)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        const T* const old_back = ptr + size;

        // Number of leading elements of [src, src+count) that lie strictly
        // outside [pos, old_back] and so keep their address after the
        // shift; the rest get moved right by `count`.
        size_type unshifted;
        if (src + count <= pos || src > old_back)
        {
            // source entirely before pos, or entirely outside the
            // string's live data -> shift touches none of it
            unshifted = count;
        }
        else if (pos <= src)
        {
            // source entirely within [pos, old_back] -> shift moves all of it
            unshifted = 0;
        }
        else
        {
            // source straddles pos: [src, pos) untouched, [pos, src+count) shifts
            unshifted = static_cast<size_type>(pos - src);
        }

        insert_shift_tail(pos, count);

        // untouched leading part: read from its original address
        detail::copy_chars(pos, src, unshifted);

        // relocated trailing part: read from its post-shift address
        detail::copy_chars(pos + unshifted, src + count + unshifted, count - unshifted);

        return pos;
    }

    // MayAlias is false when the source is known not to point into this string
    template <construct_method M, bool MayAlias = true, typename... Args>
    T* insert_capacity(T* pos, size_type count, Args&&... args)
    {
        if (count == 0)
        {
            return pos;
        }

        if constexpr (M == construct_method::from_pointer && MayAlias)
        {
            return insert_capacity_pointer_safe(pos, count, vx::forward<Args>(args)...);
        }
        else
        {
            return insert_capacity_no_alias<M>(pos, count, vx::forward<Args>(args)...);
        }
    }

    template <typename op_growth_policy, construct_method M, typename... Args>
    expected<T*, error> insert_reallocate(T* pos, size_type count, Args&&... args)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        VX_RET_UNEXPECTED_ERR_IF(count > max_size() - size, err::size_error);
        const size_type new_size = size + count;
        const size_type new_capacity = op_growth_policy::next_capacity(capacity, new_size, max_size());
        VX_ASSERT(new_capacity > capacity);

        pointer new_ptr = m_allocator().allocate(new_capacity + 1);
        VX_RET_UNEXPECTED_ERR_IF(!new_ptr, err::out_of_memory);

        const size_type off = static_cast<size_type>(pos - ptr);

        range::construct(new_ptr, new_size + 1);
        // copy first range
        detail::copy_chars(new_ptr, ptr, off);

        pointer dst = new_ptr + off;

        if constexpr (M == construct_method::from_char)
        {
            *dst = T(vx::forward<Args>(args)...);
        }
        else if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(dst, count, vx::forward<Args>(args)...);
        }
        else
        {
            static_assert(M == construct_method::from_pointer, "invalid tag");
            detail::copy_chars(dst, vx::forward<Args>(args)..., count);
        }

        // copy second range (includes null terminator)
        detail::copy_chars(dst + count, pos, (size - off) + 1);

        // destroy original range
        destroy_and_deallocate(ptr, size, capacity);

        ptr = new_ptr;
        size = new_size;
        capacity = new_capacity;

        return dst;
    }

    // Offsett based insertion with runtime range checks.
    template <typename op_growth_policy, construct_method M, bool MayAlias = true, typename... Args>
    expected<iterator, error> insert_checked(size_type off, size_type count, Args&&... args)
    {
        VX_RET_UNEXPECTED_ERR_IF(off > m_data().size, err::out_of_range);
        pointer ptr = m_data().ptr + off;

        const size_type available = m_data().capacity - m_data().size;
        if (count <= available)
        {
            ptr = insert_capacity<M, MayAlias>(ptr, count, vx::forward<Args>(args)...);
            return ptr;
        }
        else
        {
            const auto ok = insert_reallocate<op_growth_policy, M>(ptr, count, vx::forward<Args>(args)...);
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok.error());
            return ok.value();
        }
    }

    // Iterator based insertion with no runtime checks (only assert)
    template <typename op_growth_policy, construct_method M, bool MayAlias = true, typename... Args>
    iterator insert_unchecked(const_iterator pos, size_type count, Args&&... args)
    {
        VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos);
        auto ptr = const_cast<pointer>(pos.ptr());

        const size_type available = m_data().capacity - m_data().size;
        if (count <= available)
        {
            ptr = insert_capacity<M, MayAlias>(ptr, count, vx::forward<Args>(args)...);
            return iterator(ptr);
        }
        else
        {
            const auto ok = insert_reallocate<op_growth_policy, M>(ptr, count, vx::forward<Args>(args)...);
            VX_VERIFY(ok);
            return iterator(ok.value());
        }
    }

public:

    //=========================================================================
    // insert
    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, const basic_string& other)
    {
        return insert<op_growth_policy>(off, other.data(), other.size());
    }

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, const basic_string& other, size_type other_off, size_type count = npos)
    {
        VX_RET_UNEXPECTED_ERR_IF(!detail::check_offset(other.size(), other_off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), other_off, count));
        return insert_checked<op_growth_policy, construct_method::from_pointer>(off, count, other.data() + other_off);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, const T c)
    {
        return insert_checked<op_growth_policy, construct_method::from_char>(off, 1, c);
    }

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, size_type count, const T c)
    {
        return insert_checked<op_growth_policy, construct_method::from_char_count>(off, count, c);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, const T* const s)
    {
        const size_type count = static_cast<size_type>(str::length(s));
        return insert_checked<op_growth_policy, construct_method::from_pointer>(off, count, s);
    }

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, const T* const s, size_type count)
    {
        return insert_checked<op_growth_policy, construct_method::from_pointer>(off, count, s);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert(size_type off, std::initializer_list<T> init)
    {
        const size_type count = static_cast<size_type>(init.size());
        return insert_checked<op_growth_policy, construct_method::from_pointer, false>(off, count, init.begin());
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy, typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    expected<iterator, error> insert(size_type off, IT first, IT last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return insert_checked<op_growth_policy, construct_method::from_pointer>(off, count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return insert_checked<op_growth_policy, construct_method::from_pointer>(off, count, first);
        }
        else
        {
            const basic_string tmp(first, last, get_allocator());
            return insert_checked<op_growth_policy, construct_method::from_pointer, false>(off, tmp.size(), tmp.data());
        }
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy, typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    expected<iterator, error> insert(size_type off, const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        return insert_checked<op_growth_policy, construct_method::from_pointer>(off, count, other.data());
    }

    template <typename op_growth_policy = growth_policy, typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    expected<iterator, error> insert(size_type off, const S& other, size_type other_off, size_type count = npos)
    {
        VX_RET_UNEXPECTED_ERR_IF(!detail::check_offset(other.size(), other_off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), other_off, count));
        return insert_checked<op_growth_policy, construct_method::from_pointer>(off, count, other.data() + other_off);
    }

    //=========================================================================
    // insert: the source must not point into this string (only asserted).
    // Smaller code than insert, which handles that case.
    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert_assume_no_alias(size_type off, const T* const s, size_type count)
    {
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(s, s + count);
        return insert_checked<op_growth_policy, construct_method::from_pointer, false>(off, count, s);
    }

    template <typename op_growth_policy = growth_policy>
    expected<iterator, error> insert_assume_no_alias(size_type off, const T* const s)
    {
        return insert_assume_no_alias<op_growth_policy>(off, s, static_cast<size_type>(str::length(s)));
    }

    template <typename op_growth_policy = growth_policy, typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    expected<iterator, error> insert_assume_no_alias(size_type off, const S& other)
    {
        return insert_assume_no_alias<op_growth_policy>(off, other.data(), static_cast<size_type>(other.size()));
    }

    //=========================================================================
    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, const basic_string& other)
    {
        return insert<op_growth_policy>(pos, other.data(), other.size());
    }

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, const basic_string& other, size_type other_off, size_type count = npos)
    {
        if (!detail::check_offset(other.size(), other_off))
        {
            VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos);
            return iterator(const_cast<pointer>(pos.ptr()));
        }
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), other_off, count));
        return insert_unchecked<op_growth_policy, construct_method::from_pointer>(pos, count, other.data() + other_off);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, const T c)
    {
        return insert_unchecked<op_growth_policy, construct_method::from_char>(pos, 1, c);
    }

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, const size_type count, const T c)
    {
        return insert_unchecked<op_growth_policy, construct_method::from_char_count>(pos, count, c);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, const T* const s, size_type count)
    {
        return insert_unchecked<op_growth_policy, construct_method::from_pointer>(pos, count, s);
    }

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, const T* const s)
    {
        const size_type count = static_cast<size_type>(str::length(s));
        return insert_unchecked<op_growth_policy, construct_method::from_pointer>(pos, count, s);
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy>
    iterator insert(const_iterator pos, std::initializer_list<T> init)
    {
        const size_type count = static_cast<size_type>(init.size());
        return insert_unchecked<op_growth_policy, construct_method::from_pointer, false>(pos, count, init.begin());
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy, typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    iterator insert(const_iterator pos, IT first, IT last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return insert_unchecked<op_growth_policy, construct_method::from_pointer>(pos, count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            const size_type count = static_cast<size_type>(vx::distance(first, last));
            return insert_unchecked<op_growth_policy, construct_method::from_pointer>(pos, count, first);
        }
        else
        {
            const basic_string tmp(first, last, get_allocator());
            return insert_unchecked<op_growth_policy, construct_method::from_pointer, false>(pos, tmp.size(), tmp.data());
        }
    }

    //=========================================================================

    template <typename op_growth_policy = growth_policy, typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    iterator insert(const_iterator pos, const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        return insert_unchecked<op_growth_policy, construct_method::from_pointer>(pos, count, other.data());
    }

    template <typename op_growth_policy = growth_policy, typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    iterator insert(const_iterator pos, const S& other, size_type other_off, size_type count = npos)
    {
        if (!detail::check_offset(other.size(), other_off))
        {
            VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos);
            return iterator(const_cast<pointer>(pos.ptr()));
        }
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), other_off, count));
        return insert_unchecked<op_growth_policy, construct_method::from_pointer>(pos, count, other.data() + other_off);
    }

public:

    //=========================================================================
    // memory
    //=========================================================================

    void clear()
    {
        if (!is_static_buffer())
        {
            auto& ptr = m_data().ptr;
            auto& size = m_data().size;

            range::destroy(ptr + 1, size);
            size = 0;
            *ptr = T();
        }
    }

    void clear_and_deallocate()
    {
        destroy_and_deallocate(m_data().ptr, m_data().size, m_data().capacity);
        construct_empty();
    }

    success shrink_to_fit()
    {
        const size_type size = m_data().size;

        if (size == 0)
        {
            destroy_range();
            return success{};
        }

        if (m_data().capacity == size)
        {
            return success{};
        }

        return reallocate_buffer(size);
    }

    // swap keeps allocator and buffer_type glued together, same reasoning as move:
    // each buffer_type must stay paired with the allocator that produced it
    void swap(basic_string& other) noexcept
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

    bool full() const noexcept
    {
        return m_data().size == max_size();
    }

    size_type size() const noexcept
    {
        return m_data().size;
    }

    size_type length() const noexcept
    {
        return size();
    }

    size_type size_bytes() const noexcept
    {
        return size() * sizeof(T);
    }

    size_type max_size() const noexcept
    {
        const size_type alloc_max = static_cast<size_type>(
            mem::allocator_traits<allocator_type>::max_size(m_allocator()));

        if (alloc_max == 0)
        {
            return 0;
        }

        return (vx::min)(static_cast<size_type>(std::numeric_limits<difference_type>::max()),
            static_cast<size_type>(alloc_max - 1));
    }

    size_type capacity() const noexcept
    {
        return m_data().capacity;
    }

    //=========================================================================
    // reserve
    //=========================================================================

    success reserve(size_type new_capacity)
    {
        if (new_capacity <= m_data().capacity)
        {
            return success{};
        }

        VX_RET_ERR_IF(new_capacity > max_size(), err::size_error);
        return reallocate_buffer(new_capacity);
    }

    //=========================================================================
    // resize
    //=========================================================================

    success resize(size_type new_size, const T c = T())
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        if (new_size == size)
        {
            return success{};
        }

        if (new_size < size)
        {
            const size_type shrink_count = size - new_size;
            pointer end_ptr = ptr + new_size;
            range::destroy(end_ptr + 1, shrink_count);
            *end_ptr = T();
            m_data().size = new_size;
            return success{};
        }

        const size_type count = new_size - size;
        return append_n<ratio_growth_policy<1, 1>, construct_method::from_char_count>(count, c);
    }

    //=========================================================================
    // push back
    //=========================================================================

private:

    void push_back_unchecked(const T c)
    {
        // Local copy of size on purpose: the element writes go through a T*, which
        // the compiler may not assume leaves our members alone (a char write can
        // alias anything). Do not change this back to ++m_data().size.
        const size_type size = m_data().size;
        T* const dst = m_data().ptr + size;
        m_data().size = size + 1;

        // new terminator slot; dst is already alive
        mem::construct_in_place(dst + 1);
        dst[0] = c;
        dst[1] = T();
    }

public:

    template <typename op_growth_policy = growth_policy>
    success push_back(const T c)
    {
        if (m_data().size < m_data().capacity)
        {
            push_back_unchecked(c);
            return success{};
        }

        return append_reallocate<op_growth_policy, construct_method::from_char>(1, c);
    }

    //=========================================================================
    // erase
    //=========================================================================

private:

    T* erase_n(T* pos, size_type count)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        if (count == 0)
        {
            return pos;
        }

        const size_type off = static_cast<size_type>(pos - ptr);
        const size_type new_size = size - count;
        const size_type tail_count = size - off - count;

        // Move the tail plus the null terminator
        // old end:  ptr[size] == '\0'
        // new end:  ptr[new_size] must become '\0'
        detail::move_chars(ptr + off, ptr + off + count, tail_count + 1);

        // terminator at new_size stays alive; destroy the `count` slots after it
        range::destroy(ptr + new_size + 1, count);

        size = new_size;
        return pos;
    }

public:

    expected<iterator, error> erase(size_type off = 0, size_type count = npos)
    {
        VX_RET_UNEXPECTED_ERR_IF(off > size(), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        auto ptr = m_data().ptr + off;
        ptr = erase_n(ptr, count);
        return iterator(ptr);
    }

    iterator erase(const_iterator pos)
    {
        VX_DETAIL_ASSERT_CONTIG_ERASABLE_POSITION(pos);
        auto ptr = const_cast<T*>(pos.ptr());
        return iterator(erase_n(ptr, 1));
    }

    iterator erase(const_iterator first, const_iterator last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        auto ptr = const_cast<T*>(first.ptr());
        return iterator(erase_n(ptr, count));
    }

    //=========================================================================
    // pop_back
    //=========================================================================

    void pop_back()
    {
        const size_type size = m_data().size;

        if (size > 0)
        {
            T* const last = m_data().ptr + size;
            m_data().size = size - 1;
            mem::destroy_in_place(last);
            *(last - 1) = T();
        }
    }

    //=========================================================================
    // copy
    //=========================================================================

    size_type copy(T* dst, size_type count, size_type off = 0) const
    {
        if (!detail::check_offset(size(), off))
        {
            return 0;
        }
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        detail::copy_chars(dst, m_data().ptr + off, count);
        return count;
    }

    //=========================================================================
    // substr
    //=========================================================================

    basic_string substr(size_type off = 0, size_type count = npos) const
    {
        if (!detail::check_offset(size(), off))
        {
            return basic_string(m_allocator());
        }
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return basic_string(m_data().ptr + off, count, m_allocator());
    }

    //=========================================================================
    // views
    //=========================================================================

    basic_string_view<T> view(size_type off = 0, size_type count = npos) const noexcept
    {
        if (!detail::check_offset(size(), off))
        {
            return basic_string_view<T>();
        }
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return basic_string_view<T>(m_data().ptr + off, count);
    }

    //=========================================================================
    // replace
    //=========================================================================

private:

    void replace_shift_tail(pointer pos, size_type in_count, size_type out_count)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        if (in_count > out_count)
        {
            const size_type diff = in_count - out_count;
            const pointer back = ptr + size + 1;
            range::construct(back, diff);

            const size_type tail_count = static_cast<size_type>(back - (pos + out_count));
            detail::move_chars(pos + in_count, pos + out_count, tail_count);

            size += diff;
        }
        else if (in_count < out_count)
        {
            const size_type diff = out_count - in_count;
            const pointer back = ptr + size + 1;
            const size_type tail_count = static_cast<size_type>(back - (pos + out_count));
            detail::move_chars(pos + in_count, pos + out_count, tail_count);

            range::destroy(back - diff, diff);

            size -= diff;
        }
    }

    template <construct_method M, typename... Args>
    void replace_capacity_no_alias(pointer pos, size_type in_count, size_type out_count, Args&&... args)
    {
        replace_shift_tail(pos, in_count, out_count);

        if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(pos, in_count, vx::forward<Args>(args)...);
        }
        else
        {
            static_assert(M == construct_method::from_pointer, "invalid tag");
            detail::copy_chars(pos, vx::forward<Args>(args)..., in_count);
        }
    }

    void replace_capacity_pointer_safe(pointer pos, size_type in_count, size_type out_count, const T* src)
    {
        if (in_count <= out_count)
        {
            // Shrinking or same size: write the replacement first (memmove
            // semantics), then shift. The write only touches
            // [pos, pos + in_count), inside the replaced range, which the
            // shift never reads. The source is intact when read.
            detail::move_chars(pos, src, in_count);
            replace_shift_tail(pos, in_count, out_count);
            return;
        }

        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        // computed BEFORE the shift changes size/the buffer
        const T* const old_terminator = ptr + size;
        const T* const shift_start = pos + out_count;
        const difference_type diff = static_cast<difference_type>(in_count) - static_cast<difference_type>(out_count);

        size_type unshifted;
        if (src + in_count <= shift_start || src > old_terminator)
        {
            // source entirely before the shifted region, or entirely
            // outside the string's live data -> shift touches none of it
            unshifted = in_count;
        }
        else if (shift_start <= src)
        {
            // source entirely within the shifted region -> all of it moves
            unshifted = 0;
        }
        else
        {
            // source straddles shift_start: [src, shift_start) stays put,
            // [shift_start, src + in_count) moves with the shift
            unshifted = static_cast<size_type>(shift_start - src);
        }

        replace_shift_tail(pos, in_count, out_count);

        detail::move_chars(pos, src, unshifted);
        detail::move_chars(pos + unshifted, src + unshifted + diff, in_count - unshifted);
    }

    template <construct_method M, bool MayAlias = true, typename... Args>
    void replace_capacity(pointer pos, size_type in_count, size_type out_count, Args&&... args)
    {
        if (in_count == 0 && out_count == 0)
        {
            return;
        }

        if constexpr (M == construct_method::from_pointer && MayAlias)
        {
            replace_capacity_pointer_safe(pos, in_count, out_count, vx::forward<Args>(args)...);
        }
        else
        {
            replace_capacity_no_alias<M>(pos, in_count, out_count, vx::forward<Args>(args)...);
        }
    }

    template <construct_method M, typename... Args>
    success replace_reallocate(T* pos, size_type in_count, size_type out_count, size_type new_capacity, Args&&... args)
    {
        auto& ptr = m_data().ptr;
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        pointer new_ptr = m_allocator().allocate(new_capacity + 1);
        VX_RET_ERR_IF(!new_ptr, err::out_of_memory);

        const size_type off = static_cast<size_type>(pos - ptr);
        const size_type new_size = size - out_count + in_count;
        pointer dst = new_ptr + off;

        // copy prefix [ptr, ptr + size) to [new_ptr, ...), then construct suffix [ptr + size, ...)
        range::construct(new_ptr, new_size + 1);
        detail::copy_chars(new_ptr, ptr, off);

        if constexpr (M == construct_method::from_char_count)
        {
            detail::fill_chars(dst, in_count, vx::forward<Args>(args)...);
        }
        else
        {
            static_assert(M == construct_method::from_pointer, "invalid tag");
            detail::copy_chars(dst, vx::forward<Args>(args)..., in_count);
        }

        // copy second range
        detail::copy_chars(dst + in_count, pos + out_count, (size - off - out_count) + 1);

        // destroy original range
        destroy_and_deallocate(ptr, size, capacity);

        ptr = new_ptr;
        size = new_size;
        capacity = new_capacity;

        return success{};
    }

    template <construct_method M, bool MayAlias = true, typename... Args>
    success replace_n(const T* pos, size_type in_count, size_type out_count, Args&&... args)
    {
        auto& size = m_data().size;
        auto& capacity = m_data().capacity;

        // out_count is always <= size here (callers clamp it via
        // clamp_suffix_size), so this subtraction can't underflow.
        VX_ASSERT(out_count <= size);
        const size_type base = size - out_count;

        // overflow-safe: if in_count were added to base directly, a huge
        // in_count could wrap size_type back into range and slip past a
        // post-hoc "new_size > max_size()" check. Checking against the
        // remaining headroom first avoids ever forming the wrapped value.
        VX_RET_ERR_IF(in_count > max_size() - base, err::size_error);
        const size_type new_size = base + in_count;

        auto ptr = const_cast<T*>(pos);

        if (new_size <= capacity)
        {
            replace_capacity<M, MayAlias>(ptr, in_count, out_count, vx::forward<Args>(args)...);
            return success{};
        }

        // grow like append and insert do, so repeated replaces do not reallocate every time
        const size_type new_capacity = growth_policy::next_capacity(capacity, new_size, max_size());
        return replace_reallocate<M>(ptr, in_count, out_count, new_capacity, vx::forward<Args>(args)...);
    }

public:

    success replace(size_type off, size_type count, const basic_string& other)
    {
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return replace_n<construct_method::from_pointer>(m_data().ptr + off, other.size(), count, other.data());
    }

    success replace(size_type off, size_type count, const basic_string& other, size_type other_off, size_type count2 = npos)
    {
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        VX_RET_ERR_IF(!detail::check_offset(other.size(), other_off), err::out_of_range);

        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        count2 = static_cast<size_type>(detail::clamp_suffix_size(other.size(), other_off, count2));
        return replace_n<construct_method::from_pointer>(m_data().ptr + off, count2, count, other.data() + other_off);
    }

    //=========================================================================

    success replace(size_type off, size_type count, size_type count2, const T c)
    {
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return replace_n<construct_method::from_char_count>(m_data().ptr + off, count2, count, c);
    }

    //=========================================================================

    success replace(size_type off, size_type count, const T* const s)
    {
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        const size_type count2 = static_cast<size_type>(str::length(s));
        return replace_n<construct_method::from_pointer>(m_data().ptr + off, count2, count, s);
    }

    success replace(size_type off, size_type count, const T* const s, size_type count2)
    {
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return replace_n<construct_method::from_pointer>(m_data().ptr + off, count2, count, s);
    }

    //=========================================================================

    success replace(size_type off, size_type count, std::initializer_list<T> init)
    {
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        const size_type count2 = static_cast<size_type>(init.size());
        return replace_n<construct_method::from_pointer, false>(m_data().ptr + off, count2, count, init.begin());
    }

    //=========================================================================

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success replace(size_type off, size_type count, IT first, IT last)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            const size_type count2 = static_cast<size_type>(vx::distance(first, last));
            return replace_n<construct_method::from_pointer>(m_data().ptr + off, count2, count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            const size_type count2 = static_cast<size_type>(vx::distance(first, last));
            return replace_n<construct_method::from_pointer>(m_data().ptr + off, count2, count, first);
        }
        else
        {
            const basic_string tmp(first, last, get_allocator());
            return replace_n<construct_method::from_pointer, false>(m_data().ptr + off, tmp.size(), count, tmp.data());
        }
    }

    //=========================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success replace(size_type off, size_type count, const S& other)
    {
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        const size_type count2 = static_cast<size_type>(other.size());
        return replace_n<construct_method::from_pointer>(m_data().ptr + off, count2, count, other.data());
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success replace(size_type off, size_type count, const S& other, size_type other_off, size_type count2 = npos)
    {
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        VX_RET_ERR_IF(!detail::check_offset(other.size(), other_off), err::out_of_range);

        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        count2 = static_cast<size_type>(detail::clamp_suffix_size(other.size(), other_off, count2));
        return replace_n<construct_method::from_pointer>(m_data().ptr + off, count2, count, other.data() + other_off);
    }

    //=========================================================================
    // replace: the source must not point into this string (only asserted).
    // Smaller code than replace, which handles that case.
    //=========================================================================

    success replace_assume_no_alias(size_type off, size_type count, const T* const s, size_type count2)
    {
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(s, s + count2);
        VX_RET_ERR_IF(!detail::check_offset(size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return replace_n<construct_method::from_pointer, false>(m_data().ptr + off, count2, count, s);
    }

    success replace_assume_no_alias(size_type off, size_type count, const T* const s)
    {
        return replace_assume_no_alias(off, count, s, static_cast<size_type>(str::length(s)));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success replace_assume_no_alias(size_type off, size_type count, const S& other)
    {
        return replace_assume_no_alias(off, count, other.data(), static_cast<size_type>(other.size()));
    }

    //=========================================================================
    //=========================================================================

    success replace(const_iterator first, const_iterator last, const basic_string& other)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        return replace_n<construct_method::from_pointer>(first.ptr(), other.size(), count, other.data());
    }

    success replace(const_iterator first, const_iterator last, const basic_string& other, size_type other_off, size_type count2 = npos)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);
        VX_RET_ERR_IF(!detail::check_offset(other.size(), other_off), err::out_of_range);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        count2 = static_cast<size_type>(detail::clamp_suffix_size(other.size(), other_off, count2));
        return replace_n<construct_method::from_pointer>(first.ptr(), count2, count, other.data() + other_off);
    }

    //=========================================================================

    success replace(const_iterator first, const_iterator last, size_type count2, const T c)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        return replace_n<construct_method::from_char_count>(first.ptr(), count2, count, c);
    }

    //=========================================================================

    success replace(const_iterator first, const_iterator last, const T* const s)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        const size_type count2 = static_cast<size_type>(str::length(s));
        return replace_n<construct_method::from_pointer>(first.ptr(), count2, count, s);
    }

    success replace(const_iterator first, const_iterator last, const T* const s, size_type count2)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        return replace_n<construct_method::from_pointer>(first.ptr(), count2, count, s);
    }

    //=========================================================================

    success replace(const_iterator first, const_iterator last, std::initializer_list<T> init)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        const size_type count2 = static_cast<size_type>(init.size());
        return replace_n<construct_method::from_pointer, false>(first.ptr(), count2, count, init.begin());
    }

    //=========================================================================

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success replace(const_iterator first, const_iterator last, IT first2, IT last2)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first2, last2);

        const size_type count = static_cast<size_type>(vx::distance(first, last));

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            const size_type count2 = static_cast<size_type>(vx::distance(first2, last2));
            return replace_n<construct_method::from_pointer>(first.ptr(), count2, count, first2.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            const size_type count2 = static_cast<size_type>(vx::distance(first2, last2));
            return replace_n<construct_method::from_pointer>(first.ptr(), count2, count, first2);
        }
        else
        {
            const basic_string tmp(first2, last2, get_allocator());
            return replace_n<construct_method::from_pointer, false>(first.ptr(), tmp.size(), count, tmp.data());
        }
    }

    //=========================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success replace(const_iterator first, const_iterator last, const S& other)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        const size_type count2 = static_cast<size_type>(other.size());
        return replace_n<construct_method::from_pointer>(first.ptr(), count2, count, other.data());
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success replace(const_iterator first, const_iterator last, const S& other, size_type other_off, size_type count2 = npos)
    {
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last);
        VX_RET_ERR_IF(!detail::check_offset(other.size(), other_off), err::out_of_range);

        const size_type count = static_cast<size_type>(vx::distance(first, last));
        count2 = static_cast<size_type>(detail::clamp_suffix_size(other.size(), other_off, count2));
        return replace_n<construct_method::from_pointer>(first.ptr(), count2, count, other.data() + other_off);
    }

    //=========================================================================
    // searching
    //=========================================================================

    bool contains(const basic_string& other) const noexcept
    {
        return find(other) != npos;
    }

    bool contains(const T c) const noexcept
    {
        return find(c) != npos;
    }

    bool contains(const T* const s) const noexcept
    {
        return find(s) != npos;
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    bool contains(const S& other) const noexcept
    {
        return find(other) != npos;
    }

    //=========================================================================

    size_type find(const basic_string& other, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    size_type find(const T c, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find(
            m_data().ptr, m_data().size, c, off));
    }

    size_type find(const T* const s, size_type off = 0) const noexcept
    {
        const size_type s_len = static_cast<size_type>(str::length(s));
        return static_cast<size_type>(str::find(
            m_data().ptr, m_data().size, s, s_len, off));
    }

    size_type find(const T* const s, size_type off, size_type count) const noexcept
    {
        return static_cast<size_type>(str::find(
            m_data().ptr, m_data().size, s, count, off));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    size_type find(const S& other, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    //=========================================================================

    size_type rfind(const basic_string& other, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::rfind(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    size_type rfind(const T c, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::rfind(
            m_data().ptr, m_data().size, c, off));
    }

    size_type rfind(const T* const s, size_type off = npos) const noexcept
    {
        const size_type s_len = static_cast<size_type>(str::length(s));
        return static_cast<size_type>(str::rfind(
            m_data().ptr, m_data().size, s, s_len, off));
    }

    size_type rfind(const T* const s, size_type off, size_type count) const noexcept
    {
        return static_cast<size_type>(str::rfind(
            m_data().ptr, m_data().size, s, count, off));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    size_type rfind(const S& other, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::rfind(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    //=========================================================================

    size_type find_first_of(const basic_string& other, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find_first_of(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    size_type find_first_of(const T c, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find(
            m_data().ptr, m_data().size, c, off));
    }

    size_type find_first_of(const T* const s, size_type off = 0) const noexcept
    {
        const size_type s_len = static_cast<size_type>(str::length(s));
        return static_cast<size_type>(str::find_first_of(
            m_data().ptr, m_data().size, s, s_len, off));
    }

    size_type find_first_of(const T* const s, size_type off, size_type count) const noexcept
    {
        return static_cast<size_type>(str::find_first_of(
            m_data().ptr, m_data().size, s, count, off));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    size_type find_first_of(const S& other, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find_first_of(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    //=========================================================================

    size_type find_last_of(const basic_string& other, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::find_last_of(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    size_type find_last_of(const T c, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::rfind(
            m_data().ptr, m_data().size, c, off));
    }

    size_type find_last_of(const T* const s, size_type off = npos) const noexcept
    {
        const size_type s_len = static_cast<size_type>(str::length(s));
        return static_cast<size_type>(str::find_last_of(
            m_data().ptr, m_data().size, s, s_len, off));
    }

    size_type find_last_of(const T* const s, size_type off, size_type count) const noexcept
    {
        return static_cast<size_type>(str::find_last_of(
            m_data().ptr, m_data().size, s, count, off));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    size_type find_last_of(const S& other, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::find_last_of(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    //=========================================================================

    size_type find_first_not_of(const basic_string& other, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find_first_not_of(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    size_type find_first_not_of(const T c, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find_first_not_of(
            m_data().ptr, m_data().size, c, off));
    }

    size_type find_first_not_of(const T* const s, size_type off = 0) const noexcept
    {
        const size_type s_len = static_cast<size_type>(str::length(s));
        return static_cast<size_type>(str::find_first_not_of(
            m_data().ptr, m_data().size, s, s_len, off));
    }

    size_type find_first_not_of(const T* const s, size_type off, size_type count) const noexcept
    {
        return static_cast<size_type>(str::find_first_not_of(
            m_data().ptr, m_data().size, s, count, off));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    size_type find_first_not_of(const S& other, size_type off = 0) const noexcept
    {
        return static_cast<size_type>(str::find_first_not_of(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    //=========================================================================

    size_type find_last_not_of(const basic_string& other, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::find_last_not_of(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    size_type find_last_not_of(const T c, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::find_last_not_of(
            m_data().ptr, m_data().size, c, off));
    }

    size_type find_last_not_of(const T* const s, size_type off = npos) const noexcept
    {
        const size_type s_len = static_cast<size_type>(str::length(s));
        return static_cast<size_type>(str::find_last_not_of(
            m_data().ptr, m_data().size, s, s_len, off));
    }

    size_type find_last_not_of(const T* const s, size_type off, size_type count) const noexcept
    {
        return static_cast<size_type>(str::find_last_not_of(
            m_data().ptr, m_data().size, s, count, off));
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    size_type find_last_not_of(const S& other, size_type off = npos) const noexcept
    {
        return static_cast<size_type>(str::find_last_not_of(
            m_data().ptr, m_data().size, other.data(), other.size(), off));
    }

    //=========================================================================
    // comparison
    //=========================================================================

    int compare(const basic_string& other) const noexcept
    {
        return str::compare(
            m_data().ptr, m_data().size,
            other.data(), other.size());
    }

    int compare(size_type off, size_type count, const basic_string& other) const noexcept
    {
        off = detail::clamp_offset(size(), off);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return str::compare(
            m_data().ptr + off, count,
            other.data(), other.size());
    }

    int compare(size_type off1, size_type count1, const basic_string& other, size_type off2, size_type count2 = npos) const noexcept
    {
        off1 = detail::clamp_offset(size(), off1);
        off2 = detail::clamp_offset(other.size(), off2);
        count1 = static_cast<size_type>(detail::clamp_suffix_size(size(), off1, count1));
        count2 = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off2, count2));
        return str::compare(
            m_data().ptr + off1, count1,
            other.data() + off2, count2);
    }

    //=========================================================================

    int compare(const T* const s) const noexcept
    {
        const size_type s_len = static_cast<size_type>(str::length(s));
        return str::compare(
            m_data().ptr, m_data().size,
            s, s_len);
    }

    int compare(size_type off, size_type count, const T* const s) const noexcept
    {
        off = detail::clamp_offset(size(), off);
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        const size_type s_len = static_cast<size_type>(str::length(s));
        return compare(off, count, s, s_len);
    }

    int compare(size_type off, size_type count1, const T* const s, size_type count2) const noexcept
    {
        off = detail::clamp_offset(size(), off);
        count1 = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count1));
        return str::compare(
            m_data().ptr + off, count1,
            s, count2);
    }

    //=========================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    int compare(const S& other) const noexcept
    {
        const size_type other_len = static_cast<size_type>(other.size());
        return str::compare(
            m_data().ptr, m_data().size,
            other.data(), other_len);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    int compare(size_type off1, size_type count1, const S& other, size_type off2, size_type count2 = npos) const noexcept
    {
        off1 = detail::clamp_offset(size(), off1);
        off2 = detail::clamp_offset(other.size(), off2);
        count1 = static_cast<size_type>(detail::clamp_suffix_size(size(), off1, count1));
        count2 = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off2, count2));
        return str::compare(
            m_data().ptr + off1, count1,
            other.data() + off2, count2);
    }

public:

    //=========================================================================
    // precondition ops
    //
    // These skip runtime checks. Preconditions are only asserted.
    //=========================================================================

    //=====================================================================
    // copy
    //=====================================================================

    size_type copy_assume_in_range(T* dst, size_type count, size_type off = 0) const
    {
        VX_ASSERT(detail::check_offset(size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        detail::copy_chars(dst, data() + off, count);
        return count;
    }

    //=====================================================================
    // substr
    //=====================================================================

    basic_string substr_assume_in_range(size_type off, size_type count) const
    {
        VX_ASSERT(detail::check_offset(size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return basic_string(data() + off, count, get_allocator());
    }

    //=====================================================================
    // views
    //=====================================================================

    basic_string_view<T> view_assume_in_range(size_type off, size_type count) const noexcept
    {
        VX_ASSERT(detail::check_offset(size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(size(), off, count));
        return basic_string_view<T>(data() + off, count);
    }

    //=====================================================================
    // assign: basic_string
    //=====================================================================

    success assign_assume_no_alias(const basic_string& other)
    {
        VX_ASSERT(this != &other);
        return assign_from_assume_no_alias<construct_method::from_string>(other.size(), other.data());
    }

    // alias-safe: self / overlapping sources are fine
    void assign_assume_capacity(const basic_string& other)
    {
        assign_from_assume_capacity<construct_method::from_string>(other.size(), other.data());
    }

    void assign_assume_no_alias_and_capacity(const basic_string& other)
    {
        VX_ASSERT(this != &other);
        assign_from_assume_capacity_no_alias<construct_method::from_string>(other.size(), other.data());
    }

    //=====================================================================

    success assign_assume_no_alias(const basic_string& other, size_type off, size_type count = npos)
    {
        VX_RET_ERR_IF(!detail::check_offset(other.size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(other.data() + off, other.data() + off + count);
        return assign_from_assume_no_alias<construct_method::from_pointer>(count, other.data() + off);
    }

    void assign_assume_capacity(const basic_string& other, size_type off, size_type count = npos)
    {
        VX_ASSERT(detail::check_offset(other.size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        assign_from_assume_capacity<construct_method::from_pointer>(count, other.data() + off);
    }

    void assign_assume_no_alias_and_capacity(const basic_string& other, size_type off, size_type count = npos)
    {
        VX_ASSERT(detail::check_offset(other.size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(other.data() + off, other.data() + off + count);
        assign_from_assume_capacity_no_alias<construct_method::from_pointer>(count, other.data() + off);
    }

    //=====================================================================
    // assign: char / count + char (cannot alias)
    //=====================================================================

    void assign_assume_capacity(const T c)
    {
        assign_from_assume_capacity<construct_method::from_char>(1, c);
    }

    void assign_assume_capacity(const size_type count, const T c)
    {
        assign_from_assume_capacity<construct_method::from_char_count>(count, c);
    }

    //=====================================================================
    // assign: null-terminated pointer
    //=====================================================================

    success assign_assume_no_alias(const T* const ptr)
    {
        const size_type count = static_cast<size_type>(str::length(ptr));
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(ptr, ptr + count);
        return assign_from_assume_no_alias<construct_method::from_pointer>(count, ptr);
    }

    void assign_assume_capacity(const T* const ptr)
    {
        const size_type count = static_cast<size_type>(str::length(ptr));
        assign_from_assume_capacity<construct_method::from_pointer>(count, ptr);
    }

    void assign_assume_no_alias_and_capacity(const T* const ptr)
    {
        const size_type count = static_cast<size_type>(str::length(ptr));
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(ptr, ptr + count);
        assign_from_assume_capacity_no_alias<construct_method::from_pointer>(count, ptr);
    }

    //=====================================================================
    // assign: pointer + count
    //=====================================================================

    success assign_assume_no_alias(const T* const ptr, size_type count)
    {
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(ptr, ptr + count);
        return assign_from_assume_no_alias<construct_method::from_pointer>(count, ptr);
    }

    void assign_assume_capacity(const T* const ptr, size_type count)
    {
        assign_from_assume_capacity<construct_method::from_pointer>(count, ptr);
    }

    void assign_assume_no_alias_and_capacity(const T* const ptr, size_type count)
    {
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(ptr, ptr + count);
        assign_from_assume_capacity_no_alias<construct_method::from_pointer>(count, ptr);
    }

    //=====================================================================
    // assign: initializer_list (cannot alias)
    //=====================================================================

    void assign_assume_capacity(std::initializer_list<T> init)
    {
        const size_type count = static_cast<size_type>(init.size());
        assign_from_assume_capacity<construct_method::from_pointer>(count, init.begin());
    }

    //=====================================================================
    // assign: iterator range
    //
    // Pointer-like iterators go through the pointer path (alias rules
    // apply). Any other iterator kind is copied element-wise directly into
    // the destination: no temporary string, no hidden allocation.
    // Requires iterators for which vx::distance does not consume the range.
    //=====================================================================

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    success assign_assume_no_alias(IT first, IT last)
    {
        static_assert(traits::is_forward_iterator<IT>::value, "the range is measured first, so it must be multi-pass");
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        const size_type count = static_cast<size_type>(vx::distance(first, last));

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first.ptr(), first.ptr() + count);
            return assign_from_assume_no_alias<construct_method::from_pointer>(count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first, first + count);
            return assign_from_assume_no_alias<construct_method::from_pointer>(count, first);
        }
        else
        {
            return assign_from_assume_no_alias<construct_method::from_iterator_range>(count, first, last);
        }
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    void assign_assume_capacity(IT first, IT last)
    {
        static_assert(traits::is_forward_iterator<IT>::value, "the range is measured first, so it must be multi-pass");
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        const size_type count = static_cast<size_type>(vx::distance(first, last));

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            assign_from_assume_capacity<construct_method::from_pointer>(count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            assign_from_assume_capacity<construct_method::from_pointer>(count, first);
        }
        else
        {
            assign_from_assume_capacity<construct_method::from_iterator_range>(count, first, last);
        }
    }

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    void assign_assume_no_alias_and_capacity(IT first, IT last)
    {
        static_assert(traits::is_forward_iterator<IT>::value, "the range is measured first, so it must be multi-pass");
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        const size_type count = static_cast<size_type>(vx::distance(first, last));

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first.ptr(), first.ptr() + count);
            assign_from_assume_capacity_no_alias<construct_method::from_pointer>(count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first, first + count);
            assign_from_assume_capacity_no_alias<construct_method::from_pointer>(count, first);
        }
        else
        {
            assign_from_assume_capacity_no_alias<construct_method::from_iterator_range>(count, first, last);
        }
    }

    //=====================================================================
    // assign: compatible string / string_view
    //=====================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success assign_assume_no_alias(const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(other.data(), other.data() + count);
        return assign_from_assume_no_alias<construct_method::from_pointer>(count, other.data());
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    void assign_assume_capacity(const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        assign_from_assume_capacity<construct_method::from_pointer>(count, other.data());
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    void assign_assume_no_alias_and_capacity(const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(other.data(), other.data() + count);
        assign_from_assume_capacity_no_alias<construct_method::from_pointer>(count, other.data());
    }

    //=====================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    success assign_assume_no_alias(const S& other, size_type off, size_type count = npos)
    {
        VX_RET_ERR_IF(!detail::check_offset(other.size(), off), err::out_of_range);
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(other.data() + off, other.data() + off + count);
        return assign_from_assume_no_alias<construct_method::from_pointer>(count, other.data() + off);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    void assign_assume_capacity(const S& other, size_type off, size_type count = npos)
    {
        VX_ASSERT(detail::check_offset(other.size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        assign_from_assume_capacity<construct_method::from_pointer>(count, other.data() + off);
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    void assign_assume_no_alias_and_capacity(const S& other, size_type off, size_type count = npos)
    {
        VX_ASSERT(detail::check_offset(other.size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(other.data() + off, other.data() + off + count);
        assign_from_assume_capacity_no_alias<construct_method::from_pointer>(count, other.data() + off);
    }

    //=====================================================================
    // append (append never needs an alias variant: the destination region
    // [size, size + count) can't overlap any valid source)
    //=====================================================================

    void append_assume_capacity(const basic_string& other)
    {
        append_n_assume_capacity<construct_method::from_pointer>(other.size(), other.data());
    }

    void append_assume_capacity(const basic_string& other, size_type off, size_type count = npos)
    {
        VX_ASSERT(detail::check_offset(other.size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        append_n_assume_capacity<construct_method::from_pointer>(count, other.data() + off);
    }

    //=====================================================================

    void append_assume_capacity(const T c)
    {
        append_n_assume_capacity<construct_method::from_char>(1, c);
    }

    void append_assume_capacity(size_type count, const T c)
    {
        append_n_assume_capacity<construct_method::from_char_count>(count, c);
    }

    //=====================================================================

    void append_assume_capacity(const T* const s)
    {
        const size_type count = static_cast<size_type>(str::length(s));
        append_n_assume_capacity<construct_method::from_pointer>(count, s);
    }

    void append_assume_capacity(const T* const s, const size_type count)
    {
        append_n_assume_capacity<construct_method::from_pointer>(count, s);
    }

    //=====================================================================

    void append_assume_capacity(std::initializer_list<T> init)
    {
        const size_type count = static_cast<size_type>(init.size());
        append_n_assume_capacity<construct_method::from_pointer>(count, init.begin());
    }

    //=====================================================================

    template <typename IT, VX_REQUIRES(traits::is_iterator<IT>::value)>
    void append_assume_capacity(IT first, IT last)
    {
        static_assert(traits::is_forward_iterator<IT>::value, "the range is measured first, so it must be multi-pass");
        VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);
        const size_type count = static_cast<size_type>(vx::distance(first, last));

        if constexpr (vx::detail::is_forward_pointer_iterator_of<IT, T>::value)
        {
            append_n_assume_capacity<construct_method::from_pointer>(count, first.ptr());
        }
        else if constexpr (is_pointer_to<IT, T>::value)
        {
            append_n_assume_capacity<construct_method::from_pointer>(count, first);
        }
        else
        {
            append_n_assume_capacity<construct_method::from_iterator_range>(count, first, last);
        }
    }

    //=====================================================================

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    void append_assume_capacity(const S& other)
    {
        const size_type count = static_cast<size_type>(other.size());
        append_n_assume_capacity<construct_method::from_pointer>(count, other.data());
    }

    template <typename S, VX_REQUIRES(is_compatible_string<S>::value)>
    void append_assume_capacity(const S& other, size_type off, size_type count = npos)
    {
        VX_ASSERT(detail::check_offset(other.size(), off));
        count = static_cast<size_type>(detail::clamp_suffix_size(other.size(), off, count));
        append_n_assume_capacity<construct_method::from_pointer>(count, other.data() + off);
    }

    //=====================================================================
    // buffer ownership transfer
    //
    // Buffer contract (both directions):
    //   - allocated by this string's allocator with (capacity + 1) elements
    //   - elements [0, size] are alive (the terminator slot included)
    //   - ptr[size] == T()
    //   - capacity > 0 (capacity == 0 means "static empty buffer" and is
    //     never a heap block)
    //=====================================================================

    struct released_buffer
    {
        pointer ptr;
        size_type size;
        size_type capacity;
    };

    // Detaches the heap buffer and leaves the string empty. If the string
    // was empty/static, returns { nullptr, 0, 0 }. The caller now owns the
    // block and must free it with an equal allocator using (capacity + 1).
    released_buffer release() noexcept
    {
        if (is_static_buffer())
        {
            return released_buffer{ nullptr, 0, 0 };
        }

        const released_buffer out{ m_data().ptr, m_data().size, m_data().capacity };
        construct_empty();
        return out;
    }

    // Takes ownership of a buffer satisfying the contract above. The
    // current contents are destroyed and freed first. On error the passed
    // buffer is NOT adopted and remains the caller's responsibility.
    success acquire(pointer new_ptr, size_type new_size, size_type new_capacity)
    {
        VX_ASSERT(new_ptr != nullptr);
        VX_ASSERT(new_ptr != m_data().ptr);
        VX_ASSERT(new_size <= new_capacity);
        VX_ASSERT(new_ptr[new_size] == T());

        VX_RET_ERR_IF(new_capacity == 0 || new_capacity > max_size(), err::size_error);

        destroy_and_deallocate(m_data().ptr, m_data().size, m_data().capacity);

        m_data().ptr = new_ptr;
        m_data().size = new_size;
        m_data().capacity = new_capacity;

        return success{};
    }

    //=====================================================================
    // resize
    //=====================================================================

    void resize_assume_capacity(size_type new_size, const T c = T())
    {
        VX_ASSERT(new_size <= m_data().capacity);

        auto& ptr = m_data().ptr;
        auto& size = m_data().size;

        if (new_size == size)
        {
            return;
        }

        if (new_size < size)
        {
            const size_type shrink_count = size - new_size;
            pointer end_ptr = ptr + new_size;
            range::destroy(end_ptr + 1, shrink_count);
            *end_ptr = T();
            size = new_size;
            return;
        }

        const size_type count = new_size - size;
        append_capacity<construct_method::from_char_count>(count, c);
    }

    //=====================================================================
    // push back
    //=====================================================================

    void push_back_assume_capacity(const T c)
    {
        VX_ASSERT(m_data().size < m_data().capacity);
        push_back_unchecked(c);
    }

    //=====================================================================
    // erase
    //=====================================================================

    iterator erase_assume_in_range(size_type off, size_type count)
    {
        VX_ASSERT(off <= size());
        VX_ASSERT(count <= size() - off);
        return iterator(erase_n(m_data().ptr + off, count));
    }

    //=====================================================================
    // pop_back
    //=====================================================================

    void pop_back_assume_nonempty()
    {
        const size_type size = m_data().size;
        VX_ASSERT(size > 0);

        T* const last = m_data().ptr + size;
        m_data().size = size - 1;
        mem::destroy_in_place(last);
        *(last - 1) = T();
    }
};

//=========================================================================
// swap
//=========================================================================

template <typename T, typename Allocator>
void swap(basic_string<T, Allocator>& a, basic_string<T, Allocator>& b) noexcept
{
    a.swap(b);
}

//=========================================================================
// binary + operators
//=========================================================================

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const basic_string<T, Allocator>& lhs, const basic_string<T, Allocator>& rhs)
{
    basic_string<T, Allocator> result(lhs.get_allocator());
    const auto r = result.reserve(lhs.size() + rhs.size());
    VX_VERIFY(r);

    result.append_assume_capacity(lhs);
    result.append_assume_capacity(rhs);

    return result;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(basic_string<T, Allocator>&& lhs, basic_string<T, Allocator>&& rhs)
{
    lhs += rhs;
    return vx::move(lhs);
}

//=========================================================================

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const basic_string<T, Allocator>& lhs, const T rhs)
{
    basic_string<T, Allocator> result(lhs);
    result += rhs;
    return result;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const T lhs, const basic_string<T, Allocator>& rhs)
{
    basic_string<T, Allocator> result(1, lhs, rhs.get_allocator());
    result += rhs;
    return result;
}

//=========================================================================

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const basic_string<T, Allocator>& lhs, const T* const rhs)
{
    basic_string<T, Allocator> result(lhs);
    result += rhs;
    return result;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const T* const lhs, const basic_string<T, Allocator>& rhs)
{
    basic_string<T, Allocator> result(lhs, rhs.get_allocator());
    result += rhs;
    return result;
}

//=========================================================================

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(basic_string<T, Allocator>&& lhs, const basic_string<T, Allocator>& rhs)
{
    lhs += rhs;
    return vx::move(lhs);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const basic_string<T, Allocator>& lhs, basic_string<T, Allocator>&& rhs)
{
    const typename basic_string<T, Allocator>::size_type front = 0;
    const auto ok = rhs.insert(front, lhs.data(), lhs.size());
    VX_VERIFY(ok);
    return vx::move(rhs);
}

//=========================================================================

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(basic_string<T, Allocator>&& lhs, const T rhs)
{
    lhs += rhs;
    return vx::move(lhs);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const T lhs, basic_string<T, Allocator>&& rhs)
{
    using size_type = typename basic_string<T, Allocator>::size_type;
    const size_type front = 0;
    const auto ok = rhs.insert(front, size_type{ 1 }, lhs);
    VX_VERIFY(ok);
    return vx::move(rhs);
}

//=========================================================================

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(basic_string<T, Allocator>&& lhs, const T* const rhs)
{
    lhs += rhs;
    return vx::move(lhs);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const T* const lhs, basic_string<T, Allocator>&& rhs)
{
    const typename basic_string<T, Allocator>::size_type front = 0;
    const auto ok = rhs.insert(front, lhs);
    VX_VERIFY(ok);
    return vx::move(rhs);
}

//=========================================================================
// comparison operators
//=========================================================================

template <typename T, typename Allocator>
bool operator==(const basic_string<T, Allocator>& lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return lhs.size() == rhs.size() && lhs.compare(rhs) == 0;
}

template <typename T, typename Allocator>
bool operator==(const basic_string<T, Allocator>& lhs, const T* const rhs) noexcept
{
    return lhs.compare(rhs) == 0;
}

template <typename T, typename Allocator>
bool operator==(const T* const lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return rhs.compare(lhs) == 0;
}

template <typename T, typename Allocator>
bool operator!=(const basic_string<T, Allocator>& lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return lhs.size() != rhs.size() || lhs.compare(rhs) != 0;
}

template <typename T, typename Allocator>
bool operator!=(const basic_string<T, Allocator>& lhs, const T* const rhs) noexcept
{
    return lhs.compare(rhs) != 0;
}

template <typename T, typename Allocator>
bool operator!=(const T* const lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return rhs.compare(lhs) != 0;
}

template <typename T, typename Allocator>
bool operator<(const basic_string<T, Allocator>& lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

template <typename T, typename Allocator>
bool operator<(const basic_string<T, Allocator>& lhs, const T* const rhs) noexcept
{
    return lhs.compare(rhs) < 0;
}

template <typename T, typename Allocator>
bool operator<(const T* const lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return rhs.compare(lhs) > 0;
}

template <typename T, typename Allocator>
bool operator>(const basic_string<T, Allocator>& lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return lhs.compare(rhs) > 0;
}

template <typename T, typename Allocator>
bool operator>(const basic_string<T, Allocator>& lhs, const T* const rhs) noexcept
{
    return lhs.compare(rhs) > 0;
}

template <typename T, typename Allocator>
bool operator>(const T* const lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return rhs.compare(lhs) < 0;
}

template <typename T, typename Allocator>
bool operator<=(const basic_string<T, Allocator>& lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return lhs.compare(rhs) <= 0;
}

template <typename T, typename Allocator>
bool operator<=(const basic_string<T, Allocator>& lhs, const T* const rhs) noexcept
{
    return lhs.compare(rhs) <= 0;
}

template <typename T, typename Allocator>
bool operator<=(const T* const lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return rhs.compare(lhs) >= 0;
}

template <typename T, typename Allocator>
bool operator>=(const basic_string<T, Allocator>& lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return lhs.compare(rhs) >= 0;
}

template <typename T, typename Allocator>
bool operator>=(const basic_string<T, Allocator>& lhs, const T* const rhs) noexcept
{
    return lhs.compare(rhs) >= 0;
}

template <typename T, typename Allocator>
bool operator>=(const T* const lhs, const basic_string<T, Allocator>& rhs) noexcept
{
    return rhs.compare(lhs) <= 0;
}

} // namespace str

//=========================================================================

using string = str::basic_string<char>;
using wstring = str::basic_string<wchar_t>;
#if VX_HAVE_STD_CHAR8_T
using u8string = str::basic_string<char8_t>;
#endif // VX_HAVE_STD_CHAR8_T
using u16string = str::basic_string<char16_t>;
using u32string = str::basic_string<char32_t>;

} // namespace vx
