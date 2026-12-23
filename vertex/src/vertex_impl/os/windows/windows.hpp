#pragma once

#if !defined(NOMINMAX)
    #define NOMINMAX
#endif

#if !defined(WIN32_LEAN_AND_MEAN)
    #define WIN32_LEAN_AND_MEAN 1
#endif

#if !defined(STRICT)
    #define STRICT 1
#endif

#if !defined(UNICODE)
    #define UNICODE 1
#endif

#if !defined(_UNICODE)
    #define _UNICODE 1
#endif

#include <windows.h>

//=============================================================================
// definitions
//=============================================================================

typedef _Return_type_success_(return >= 0) LONG NTSTATUS;
#define STATUS_SUCCESS ((NTSTATUS)0x00000000L)

typedef unsigned __int64 QWORD;

//=============================================================================
// helpers
//=============================================================================

namespace vx {
namespace os {
namespace windows {

// NTSTATUS success check: non-negative means success
constexpr bool nt_success(LONG status) noexcept
{
    return status >= 0;
}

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

} // namespace windows
} // namespace os
} // namespace vx
