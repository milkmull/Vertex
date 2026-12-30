#pragma once

#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/verify.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/string_access.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/types.hpp"

// Declarations shared by the string functions and string types.

namespace vx {
namespace str {

using size_type = size_t;

// "Not found" result of the find functions, and "to the end" for counts.
inline constexpr size_type npos = static_cast<size_type>(-1);

//=========================================================================
// empty string
//=========================================================================

namespace detail {

template <typename C>
inline constexpr C empty_string_storage[1] = {};

} // namespace detail

// One terminator per character type, shared by all string classes. Do not
// compare pointers against it to detect an empty string: each module (dll) has
// its own copy.
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr const C* empty_string() noexcept
{
    return detail::empty_string_storage<C>;
}

//=========================================================================
// operators between compatible string types
//=========================================================================
// For two different string types with the same character type and traits.

namespace detail {

template <typename S1, typename S2>
constexpr int compare_strings(const S1& a, const S2& b) noexcept
{
    using Tr = typename S1::traits_type;

    const size_type an = a.size();
    const size_type bn = b.size();
    const size_type n = an < bn ? an : bn;
    const int r = n ? Tr::compare(a.data(), b.data(), n) : 0;

    return r != 0 ? (r < 0 ? -1 : 1) : (an < bn ? -1 : (an > bn));
}

} // namespace detail

// An operator can't report a failure, so a failed allocation is fatal. Use the
// string type's own functions to handle the error instead.
template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value && traits::is_mutable_string_like<S1>::value)>
S1 operator+(const S1& lhs, const S2& rhs) noexcept
{
    const size_type a = lhs.size();
    const size_type b = rhs.size();
    VX_VERIFY(b <= npos - a);

    S1 result(lhs);
    const err::code e = try_resize(result, a + b);
    VX_VERIFY(e == err::none);

    if (b)
    {
        mem::copy(mutable_data(result) + a, rhs.data(), b * sizeof(typename S1::value_type));
    }

    return result;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator==(const S1& lhs, const S2& rhs) noexcept
{
    return detail::compare_strings(lhs, rhs) == 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator!=(const S1& lhs, const S2& rhs) noexcept
{
    return detail::compare_strings(lhs, rhs) != 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator<(const S1& lhs, const S2& rhs) noexcept
{
    return detail::compare_strings(lhs, rhs) < 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator>(const S1& lhs, const S2& rhs) noexcept
{
    return detail::compare_strings(lhs, rhs) > 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator<=(const S1& lhs, const S2& rhs) noexcept
{
    return detail::compare_strings(lhs, rhs) <= 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator>=(const S1& lhs, const S2& rhs) noexcept
{
    return detail::compare_strings(lhs, rhs) >= 0;
}

} // namespace str
} // namespace vx
