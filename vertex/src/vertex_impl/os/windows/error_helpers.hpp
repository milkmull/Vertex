#pragma once

#include "vertex/core/error_code.hpp"
#include "vertex/core/expected.hpp"
#include "vertex/os/error_code.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

//=============================================================================
// Adapter section: the only place that knows how errors/handles are built
//=============================================================================

static DWORD win32_from_hresult(HRESULT hr) noexcept
{
    if (HRESULT_FACILITY(hr) == FACILITY_WIN32)
    {
        return HRESULT_CODE(hr);
    }

    switch (hr)
    {
        case E_OUTOFMEMORY:
        {
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        case E_ACCESSDENIED:
        {
            return ERROR_ACCESS_DENIED;
        }
        case E_INVALIDARG:
        {
            return ERROR_INVALID_PARAMETER;
        }
        case E_NOTIMPL:
        {
            return ERROR_NOT_SUPPORTED;
        }
        default:
        {
            return ERROR_INTERNAL_ERROR;
        }
    }
}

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
        return expected<T, error_info>(unexpected<error_info>(value));
    }
};

// Captures the native error at the call site.
inline failure fail()
{
    const native_error n = get_last_error(); // first thing, before anything can clobber it

    err::code c = to_error_code(n);
    if (c == err::none)
    {
        c = err::failed; // an API failed without setting a last error
    }

    return failure{ error_info(c, n) };
}

} // namespace os
} // namespace vx
