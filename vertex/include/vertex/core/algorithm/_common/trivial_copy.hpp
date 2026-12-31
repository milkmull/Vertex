#pragma once

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/traits/is_floating_point.hpp"
#include "vertex/core/traits/is_integral.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_trivially_assignable.hpp"
#include "vertex/core/traits/is_trivially_constructible.hpp"
#include "vertex/core/traits/is_trivially_destructible.hpp"
#include "vertex/core/traits/is_void.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_reference.hpp"
#include "vertex/core/traits/unwrap_enum.hpp"

namespace vx {

// declared here to avoid including all of iterator.hpp
template <typename IT>
class move_iterator;

namespace traits {

//==============================================================================
// pointer address conversion
//==============================================================================

// NOTE: is_same is required for function pointers to work
template <typename Src, typename Dst>
struct is_pointer_address_convertible : bool_constant<is_void<Src>::value || is_void<Dst>::value || is_same<typename remove_cv<Src>::type, typename remove_cv<Dst>::type>::value>
{};

//==============================================================================
// trivial copy / move categories
//==============================================================================

namespace detail {

template <typename Src, typename Dst, typename SrcRef, typename DstRef>
struct trivial_cat
{
    using src_u = typename unwrap_enum<Src>::type;
    using dst_u = typename unwrap_enum<Dst>::type;

    // Converting a non-bool to bool is not a bit copy. All other
    // combinations of bool and non-bool are fine.
    static constexpr bool is_same_size_and_comparable =
        (sizeof(Src) == sizeof(Dst)) && (is_same<bool, src_u>::value || !is_same<bool, dst_u>::value) && (is_same<src_u, dst_u>::value || (is_integral<src_u>::value && is_integral<dst_u>::value) || (is_floating_point<src_u>::value && is_floating_point<dst_u>::value));

    static constexpr bool is_bitcopy_constructible =
        is_same_size_and_comparable && is_trivially_constructible<Dst, SrcRef>::value;

    static constexpr bool is_bitcopy_assignable =
        is_same_size_and_comparable && is_trivially_assignable<DstRef, SrcRef>::value;
};

template <typename Src, typename Dst, typename SrcRef, typename DstRef>
struct trivial_cat<Src*, Dst*, SrcRef, DstRef>
{
    static constexpr bool is_bitcopy_constructible =
        is_pointer_address_convertible<Src, Dst>::value && is_trivially_constructible<Dst*, SrcRef>::value;

    static constexpr bool is_bitcopy_assignable =
        is_pointer_address_convertible<Src, Dst>::value && is_trivially_assignable<DstRef, SrcRef>::value;
};

struct false_trivial_cat
{
    static constexpr bool is_bitcopy_constructible = false;
    static constexpr bool is_bitcopy_assignable = false;
};

template <typename SrcIt, typename DstIt>
struct can_memmove_between : bool_constant<iterators_are_contiguous<SrcIt, DstIt>::value && !iterator_is_volatile<SrcIt>::value && !iterator_is_volatile<DstIt>::value>
{};

// Some iterators (ours included) keep the const of a const_iterator in value_type.
template <typename It>
using iter_element_t = typename remove_cv<iter_value_t<It>>::type;

//------------------------------------------------------------------------------
// move
//------------------------------------------------------------------------------

template <typename SrcIt, typename DstIt, bool = can_memmove_between<SrcIt, DstIt>::value>
struct iter_move_cat : trivial_cat<iter_element_t<SrcIt>, iter_element_t<DstIt>, typename remove_reference<iter_reference_t<SrcIt>>::type&&, iter_reference_t<DstIt>>
{};

template <typename SrcIt, typename DstIt>
struct iter_move_cat<SrcIt, DstIt, false> : false_trivial_cat
{};

template <typename SrcIt, typename DstIt>
struct iter_move_cat<vx::move_iterator<SrcIt>, DstIt, false> : iter_move_cat<SrcIt, DstIt>
{};

//------------------------------------------------------------------------------
// copy
//------------------------------------------------------------------------------

template <typename SrcIt, typename DstIt, bool = can_memmove_between<SrcIt, DstIt>::value>
struct iter_copy_cat : trivial_cat<iter_element_t<SrcIt>, iter_element_t<DstIt>, iter_reference_t<SrcIt>, iter_reference_t<DstIt>>
{};

template <typename SrcIt, typename DstIt>
struct iter_copy_cat<SrcIt, DstIt, false> : false_trivial_cat
{};

template <typename SrcIt, typename DstIt>
struct iter_copy_cat<vx::move_iterator<SrcIt>, DstIt, false> : iter_move_cat<SrcIt, DstIt>
{};

//------------------------------------------------------------------------------

template <typename SrcIt, typename Sent, typename DstIt>
struct sent_copy_cat : conditional<is_same<Sent, SrcIt>::value, iter_copy_cat<SrcIt, DstIt>, false_trivial_cat>::type
{};

} // namespace detail

//==============================================================================
// memmove
//
// The order is always <source, destination>. Assigning, constructing, copying
// and moving are separate questions: a type can have a trivial constructor and an
// operator= that does real work, or be trivial to move but not to copy.
//==============================================================================

// *dst = *src
template <typename SrcIt, typename DstIt = SrcIt>
struct memmove_copy_assign_is_safe : bool_constant<detail::iter_copy_cat<SrcIt, DstIt>::is_bitcopy_assignable>
{};

// *dst = move(*src)
template <typename SrcIt, typename DstIt = SrcIt>
struct memmove_move_assign_is_safe : bool_constant<detail::iter_move_cat<SrcIt, DstIt>::is_bitcopy_assignable>
{};

// construct dst from *src
template <typename SrcIt, typename DstIt = SrcIt>
struct memmove_copy_construct_is_safe : bool_constant<detail::iter_copy_cat<SrcIt, DstIt>::is_bitcopy_constructible>
{};

// construct dst from move(*src)
template <typename SrcIt, typename DstIt = SrcIt>
struct memmove_move_construct_is_safe : bool_constant<detail::iter_move_cat<SrcIt, DstIt>::is_bitcopy_constructible>
{};

// construct dst from move(*src), then destroy *src
template <typename SrcIt, typename DstIt = SrcIt>
struct memmove_relocate_is_safe : bool_constant<memmove_move_construct_is_safe<SrcIt, DstIt>::value && is_trivially_destructible<detail::iter_element_t<SrcIt>>::value>
{};

namespace detail {

// A swap is one move construction, two move assignments and one destruction.
template <typename It1, typename It2, bool = can_memmove_between<It1, It2>::value>
struct memmove_swap_is_safe_impl : bool_constant<is_same<iter_element_t<It1>, iter_element_t<It2>>::value && memmove_relocate_is_safe<It1>::value && memmove_move_assign_is_safe<It1, It2>::value && memmove_move_assign_is_safe<It2, It1>::value>
{};

template <typename It1, typename It2>
struct memmove_swap_is_safe_impl<It1, It2, false> : false_type
{};

} // namespace detail

// Exchanging elements, within one range or between two. The order doesn't matter.
template <typename It1, typename It2 = It1>
struct memmove_swap_is_safe : detail::memmove_swap_is_safe_impl<It1, It2>
{};

} // namespace traits
} // namespace vx
