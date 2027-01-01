#pragma once

#include "vertex/core/container/_common/pointer_iterator.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/addressof.hpp"
#include "vertex/core/traits/decay.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/value_type.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace detail {

//=========================================================================
// data type
//=========================================================================

template <typename T, typename SizeType = size_t>
struct dynamic_array_data
{
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = SizeType;
    using difference_type = ptrdiff_t;

    pointer ptr;
    size_type size;
    size_type capacity;

    dynamic_array_data() noexcept
        : ptr(), size(), capacity()
    {}

    dynamic_array_data release() noexcept
    {
        dynamic_array_data old = vx::move(*this);

        ptr = nullptr;
        size = 0;
        capacity = 0;

        return old;
    }

    void acquire(dynamic_array_data& other) noexcept
    {
        *this = other.release();
    }
};

//=========================================================================
// iterator helpers
//=========================================================================

template <typename P1, typename P2, typename P3, typename P4>
constexpr bool contig_range_overlaps(P1 first, P2 last, P3 begin, P4 end) noexcept
{
    // Empty range can't alias anything.
    return first != last && first < end && last > begin;
}

template <typename P1, typename P2, typename P3, typename P4>
constexpr bool contig_range_contained(P1 first, P2 last, P3 begin, P4 end) noexcept
{
    return first >= begin && first <= end && last >= begin && last <= end && first <= last;
}

template <bool include_end, typename P1, typename P2, typename P3>
constexpr bool contig_position_valid(P1 pos, P2 begin, P3 end) noexcept
{
    return pos >= begin && (include_end ? pos <= end : pos < end);
}

template <typename P1, typename P2, typename P3>
constexpr bool contig_position_insertable(P1 pos, P2 begin, P3 end) noexcept
{
    return contig_position_valid<true>(pos, begin, end);
}

template <typename P1, typename P2, typename P3>
constexpr bool contig_position_erasable(P1 pos, P2 begin, P3 end) noexcept
{
    return contig_position_valid<false>(pos, begin, end);
}

template <typename P1, typename P2, typename P3>
constexpr bool contig_ptr_outside_range(P1 addr, P2 begin, P3 end) noexcept
{
    return addr < begin || addr >= end;
}

//=========================================================================
// range dispatch
//=========================================================================

// clang-format off
template <typename C, typename IT1, typename IT2,
    bool direct =
        traits::is_pointer<IT1>::value && traits::is_pointer<IT2>::value &&
        traits::has_value_type_of<IT1, typename C::value_type>::value &&
        traits::has_value_type_of<IT2, typename C::value_type>::value,
    bool wrapped =
        detail::is_my_pointer_iterator<IT1, C>::value &&
        detail::is_my_pointer_iterator<IT2, C>::value>
// clang-format on
struct contig_range_overlap_impl
{
    static constexpr bool apply(
        const C&,
        const IT1&,
        const IT2&) noexcept
    {
        return false;
    }
};

// Raw pointers / compatible contiguous iterators.
template <typename C, typename IT1, typename IT2, bool wrapped>
struct contig_range_overlap_impl<C, IT1, IT2, true, wrapped>
{
    static constexpr bool apply(
        const C& container,
        const IT1& first,
        const IT2& last) noexcept
    {
        const auto begin = container.cbegin().ptr();
        const auto end = container.cend().ptr();

        return contig_range_overlaps(first, last, begin, end);
    }
};

// vx pointer iterators.
template <typename C, typename IT1, typename IT2>
struct contig_range_overlap_impl<C, IT1, IT2, false, true>
{
    static constexpr bool apply(
        const C& container,
        const IT1& first,
        const IT2& last) noexcept
    {
        const auto begin = container.cbegin().ptr();
        const auto end = container.cend().ptr();

        return contig_range_overlaps(
            first.ptr(), last.ptr(), begin, end);
    }
};

template <typename C, typename IT1, typename IT2>
constexpr bool assert_contig_overlaps_self(
    const C& container,
    const IT1& first,
    const IT2& last)
{
    return contig_range_overlap_impl<C, IT1, IT2>::apply(
        container, first, last);
}

//=========================================================================

// clang-format off
template <typename C, typename IT1, typename IT2,
    bool direct =
        traits::is_pointer<IT1>::value && traits::is_pointer<IT2>::value &&
        traits::has_value_type_of<IT1, typename C::value_type>::value &&
        traits::has_value_type_of<IT2, typename C::value_type>::value,
    bool wrapped =
        detail::is_my_pointer_iterator<IT1, C>::value &&
        detail::is_my_pointer_iterator<IT2, C>::value>
// clang-format on
struct contig_range_contained_impl
{
    static constexpr bool apply(
        const C&,
        const IT1&,
        const IT2&) noexcept
    {
        return true;
    }
};

template <typename C, typename IT1, typename IT2, bool wrapped>
struct contig_range_contained_impl<C, IT1, IT2, true, wrapped>
{
    static constexpr bool apply(
        const C& container,
        const IT1& first,
        const IT2& last) noexcept
    {
        const auto begin = container.cbegin().ptr();
        const auto end = container.cend().ptr();

        return contig_range_contained(first, last, begin, end);
    }
};

template <typename C, typename IT1, typename IT2>
struct contig_range_contained_impl<C, IT1, IT2, false, true>
{
    static constexpr bool apply(
        const C& container,
        const IT1& first,
        const IT2& last) noexcept
    {
        const auto begin = container.cbegin().ptr();
        const auto end = container.cend().ptr();

        return contig_range_contained(
            first.ptr(), last.ptr(), begin, end);
    }
};

template <typename C, typename IT1, typename IT2>
constexpr bool assert_contig_contained_range(
    const C& container,
    const IT1& first,
    const IT2& last)
{
    return contig_range_contained_impl<C, IT1, IT2>::apply(
        container, first, last);
}

//=========================================================================
// position validation dispatch
//=========================================================================

// clang-format off
template <bool include_end, typename C, typename IT,
    bool direct =
        traits::is_pointer<IT>::value &&
        traits::has_value_type_of<IT, typename C::value_type>::value,
    bool wrapped =
        detail::is_my_pointer_iterator<IT, C>::value>
// clang-format on
struct contig_position_valid_impl
{
    static constexpr bool apply(
        const C&,
        const IT&) noexcept
    {
        return true;
    }
};

template <bool include_end, typename C, typename IT, bool wrapped>
struct contig_position_valid_impl<include_end, C, IT, true, wrapped>
{
    static constexpr bool apply(
        const C& container,
        const IT& pos) noexcept
    {
        const auto begin = container.cbegin().ptr();
        const auto end = container.cend().ptr();

        return contig_position_valid<include_end>(pos, begin, end);
    }
};

template <bool include_end, typename C, typename IT>
struct contig_position_valid_impl<include_end, C, IT, false, true>
{
    static constexpr bool apply(
        const C& container,
        const IT& pos) noexcept
    {
        const auto begin = container.cbegin().ptr();
        const auto end = container.cend().ptr();

        return contig_position_valid<include_end>(
            pos.ptr(), begin, end);
    }
};

template <bool include_end, typename C, typename IT>
constexpr bool assert_contig_valid_position(
    const C& container,
    const IT& pos)
{
    return contig_position_valid_impl<include_end, C, IT>::apply(
        container, pos);
}

//=========================================================================
// element aliasing dispatch
//=========================================================================

// clang-format off
template <typename C, typename T,
    bool same =
        traits::is_same<
            typename traits::decay<T>::type,
            typename C::value_type
        >::value>
// clang-format on
struct not_aliasing_element_impl
{
    static constexpr bool apply(
        const C&,
        const T&) noexcept
    {
        return true;
    }
};

template <typename C, typename T>
struct not_aliasing_element_impl<C, T, true>
{
    static constexpr bool apply(
        const C& container,
        const T& value) noexcept
    {
        const T* addr = mem::addressof(value);
        const T* begin = container.data();
        const T* end = begin + container.size();

        return contig_ptr_outside_range(addr, begin, end);
    }
};

template <typename C, typename T>
constexpr bool assert_not_aliasing_element(
    const C& container,
    const T& value) noexcept
{
    return not_aliasing_element_impl<C, T>::apply(container, value);
}

//=========================================================================
// element aliasing helpers
//=========================================================================

template <typename C, typename... Args>
constexpr bool assert_not_aliasing_element_pack(const C&, const Args&...) noexcept
{
    return true;
}

template <typename C, typename Arg>
constexpr bool assert_not_aliasing_element_pack(const C& container, const Arg& value) noexcept
{
    return assert_not_aliasing_element(container, value);
}

//=========================================================================
// container-explicit versions (usable from nested classes such as unsafe_ops)
//=========================================================================

#define VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE_IN(c, first, last) \
    VX_ASSERT(!::vx::detail::assert_contig_overlaps_self((c), (first), (last)))

#define VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE_IN(c, first, last) \
    VX_ASSERT(::vx::detail::assert_contig_contained_range((c), (first), (last)))

#define VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION_IN(c, pos) \
    VX_ASSERT(::vx::detail::assert_contig_valid_position<true>((c), (pos)))

#define VX_DETAIL_ASSERT_CONTIG_ERASABLE_POSITION_IN(c, pos) \
    VX_ASSERT(::vx::detail::assert_contig_valid_position<false>((c), (pos)))

#define VX_DETAIL_ASSERT_CONTIG_VALID_POSITION_IN(c, pos) \
    VX_ASSERT(::vx::detail::assert_contig_valid_position<false>((c), (pos)))

#define VX_DETAIL_ASSERT_CONTIG_INVALID_POSITION_IN(c, pos) \
    VX_ASSERT(!::vx::detail::assert_contig_valid_position<false>((c), (pos)))

#define VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_IN(c, value) \
    VX_ASSERT(::vx::detail::assert_not_aliasing_element((c), (value)))

// The container is the first element of __VA_ARGS__, so an empty pack never
// leaves a dangling comma.
#define VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_PACK_IN(...) \
    VX_ASSERT(::vx::detail::assert_not_aliasing_element_pack(__VA_ARGS__))

//=========================================================================
// member-context versions (unchanged call sites)
//=========================================================================

#define VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE(first, last) \
    VX_DETAIL_ASSERT_CONTIG_NOT_SELF_RANGE_IN(*this, first, last)

#define VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE(first, last) \
    VX_DETAIL_ASSERT_CONTIG_CONTAINED_RANGE_IN(*this, first, last)

#define VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION(pos) \
    VX_DETAIL_ASSERT_CONTIG_INSERTABLE_POSITION_IN(*this, pos)

#define VX_DETAIL_ASSERT_CONTIG_ERASABLE_POSITION(pos) \
    VX_DETAIL_ASSERT_CONTIG_ERASABLE_POSITION_IN(*this, pos)

#define VX_DETAIL_ASSERT_CONTIG_VALID_POSITION(pos) \
    VX_DETAIL_ASSERT_CONTIG_VALID_POSITION_IN(*this, pos)

#define VX_DETAIL_ASSERT_CONTIG_INVALID_POSITION(pos) \
    VX_DETAIL_ASSERT_CONTIG_INVALID_POSITION_IN(*this, pos)

#define VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT(value) \
    VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_IN(*this, value)

#define VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_PACK(...) \
    VX_DETAIL_ASSERT_NOT_ALIASING_ELEMENT_PACK_IN(*this, ##__VA_ARGS__)

} // namespace detail
} // namespace vx
