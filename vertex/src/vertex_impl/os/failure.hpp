#pragma once

#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/os/error_code.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/native_error.hpp"

namespace vx {
namespace os {

// Result of fail(): converts to error_info, success_info or expected<T, error_info>,
// so `return fail();` works in every function of this file.
struct failure
{
    error_info value;

    constexpr operator error_info() const noexcept
    {
        return value;
    }

    // needed explicitly: failure -> error_info -> success_info would be two user conversions
    constexpr operator success_info() const noexcept
    {
        return success_info(value);
    }

    template <typename T>
    operator expected<T, error_info>() const
    {
        return expected<T, error_info>(unexpected<error_info>{ value });
    }
};

// Captures the native error at the call site.
inline failure fail()
{
    const native_error n = get_last_error();

    err::code c = to_error_code(n);
    if (c == err::none)
    {
        c = err::failed; // an API failed without setting a last error
    }

    return failure{ error_info(c, n) };
}

// A failure we detected ourselves: there is no native code to report
inline failure fail_with(err::code c) noexcept
{
    return failure{ error_info(c) };
}

// A failure whose native code did not come from GetLastError (e.g. an HRESULT)
inline failure fail_native(native_error n) noexcept
{
    err::code c = to_error_code(n);
    if (c == err::none)
    {
        c = err::failed;
    }

    return failure{ error_info(c, n) };
}

} // namespace os
} // namespace vx
