#pragma once

#include "vertex/core/string/_common/str_common.hpp"

namespace vx {
namespace str {
namespace detail {

constexpr bool check_offset(const size_type size, const size_type off) noexcept
{
    return off <= size;
}

constexpr size_type clamp_offset(const size_type size, const size_type off) noexcept
{
    return off < size ? off : size;
}

// Precondition: off <= size
constexpr size_type clamp_suffix_size(const size_type size, const size_type off, const size_type count) noexcept
{
    return count < size - off ? count : size - off;
}

} // namespace detail
} // namespace str
} // namespace vx
