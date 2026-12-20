#pragma once

#include "vertex/core/traits/integer_by_size.hpp"

namespace vx {
namespace os {

enum : size_t
{
#if defined(_WIN32)
    native_error_size = 4 // DWORD
#else
    native_error_size = 4 // int errno, stored unsigned
#endif
};

using native_error = typename traits::unsigned_by_size<native_error_size>::type;

static_assert(sizeof(native_error) == native_error_size,
    "no unsigned integer type matches the platform error size");

} // namespace os
} // namespace vx
