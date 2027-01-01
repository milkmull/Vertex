#pragma once

#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/verify.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/str_access.hpp"
#include "vertex/core/string/_common/str_common.hpp"
#include "vertex/core/string/string_compare.hpp"
#include "vertex/core/traits/string_traits.hpp"

namespace vx {
namespace str {

//=========================================================================
// operators between compatible string types
//=========================================================================
// For two different string types with the same character type.

// An operator can't report a failure, so a failed allocation is fatal. Use the
// string type's own functions to handle the error instead.
template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value && traits::is_mutable_string_like<S1>::value)>
S1 operator+(const S1& lhs, const S2& rhs) noexcept
{
    const size_type a = lhs.size();
    const size_type b = rhs.size();
    VX_VERIFY(b <= npos - a);

    S1 result(lhs);
    const error e = try_resize_for_overwrite(result, a + b);
    const bool resized = (e == err::none);
    VX_VERIFY(resized);

    mem::copy(mutable_data(result) + a, rhs.data(), b * sizeof(typename S1::value_type));

    return result;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator==(const S1& lhs, const S2& rhs) noexcept
{
    return str::compare(lhs, rhs) == 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator!=(const S1& lhs, const S2& rhs) noexcept
{
    return str::compare(lhs, rhs) != 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator<(const S1& lhs, const S2& rhs) noexcept
{
    return str::compare(lhs, rhs) < 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator>(const S1& lhs, const S2& rhs) noexcept
{
    return str::compare(lhs, rhs) > 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator<=(const S1& lhs, const S2& rhs) noexcept
{
    return str::compare(lhs, rhs) <= 0;
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_string_compatible_operator<S1, S2>::value)>
constexpr bool operator>=(const S1& lhs, const S2& rhs) noexcept
{
    return str::compare(lhs, rhs) >= 0;
}

} // namespace str
} // namespace vx
