#pragma once

#include "vertex/core/traits/integer_by_size.hpp"

namespace vx {
namespace os {

#if defined(_WIN32)
constexpr size_t native_error_size = 4; // DWORD
#else
constexpr size_t native_error_size = 4; // int errno, stored unsigned
#endif

using native_error = typename traits::unsigned_by_size<native_error_size>::type;

static_assert(sizeof(native_error) == native_error_size,
    "no unsigned integer type matches the platform error size");

} // namespace os
} // namespace vx
