#pragma once

#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

template <typename T, T... I>
struct integer_sequence
{
    static constexpr size_t size() noexcept
    {
        return sizeof...(I);
    }
};

template <size_t... I>
using index_sequence = integer_sequence<size_t, I...>;

#if defined(VX_DETAIL_TRAITS_HAS_MAKE_INTEGER_SEQ)

template <size_t N>
using make_index_sequence = __make_integer_seq<integer_sequence, size_t, N>;

#elif defined(VX_DETAIL_TRAITS_HAS_INTEGER_PACK)

template <size_t N>
using make_index_sequence = index_sequence<__integer_pack(N)...>;

#else

namespace detail {

template <typename A, typename B>
struct concat_sequence;

template <size_t... A, size_t... B>
struct concat_sequence<index_sequence<A...>, index_sequence<B...>>
{
    using type = index_sequence<A..., (sizeof...(A) + B)...>;
};

// split in half to keep recursion depth logarithmic
template <size_t N>
struct build_sequence : concat_sequence<typename build_sequence<N / 2>::type, typename build_sequence<N - N / 2>::type>
{};

template <>
struct build_sequence<0>
{
    using type = index_sequence<>;
};

template <>
struct build_sequence<1>
{
    using type = index_sequence<0>;
};

} // namespace detail

template <size_t N>
using make_index_sequence = typename detail::build_sequence<N>::type;

#endif

} // namespace traits
} // namespace vx
