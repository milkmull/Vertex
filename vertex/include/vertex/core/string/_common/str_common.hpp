#pragma once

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

// One terminator per character type, shared by all string classes. Do not
// compare pointers against it to detect an empty string: each module (dll) has
// its own copy.
template <typename C>
inline constexpr C empty_string_storage[1] = {};

template <typename C>
constexpr const C* empty_string() noexcept
{
    return empty_string_storage<C>;
}

} // namespace detail

} // namespace str
} // namespace vx
