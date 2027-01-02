#include "vertex/os/system_info.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

using RtlGetVersion_t = NTSTATUS(WINAPI*)(OSVERSIONINFOW*);

success_info get_version(version& out)
{
    out = version{};

    // GetVersionEx reports an old version unless the program has a manifest
    const HMODULE ntdll = ::GetModuleHandleW(L"ntdll.dll");
    if (!ntdll)
    {
        return fail();
    }

    const auto RtlGetVersion = reinterpret_cast<RtlGetVersion_t>(
        reinterpret_cast<void*>(::GetProcAddress(ntdll, "RtlGetVersion")));
    if (!RtlGetVersion)
    {
        return fail();
    }

    OSVERSIONINFOW info{};
    info.dwOSVersionInfoSize = sizeof(info);

    const NTSTATUS status = RtlGetVersion(&info);
    if (!windows::nt_success(status))
    {
        return success_info(err::system_error, static_cast<native_error>(status));
    }

    out.major = info.dwMajorVersion;
    out.minor = info.dwMinorVersion;
    out.patch = info.dwBuildNumber;
    return success_info{};
}

uint32_t get_processor_count() noexcept
{
    // GetSystemInfo only counts the current group, which has at most 64
    const DWORD count = ::GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    return count != 0 ? static_cast<uint32_t>(count) : 1;
}

size_t get_page_size() noexcept
{
    SYSTEM_INFO info{};
    ::GetSystemInfo(&info);
    return static_cast<size_t>(info.dwPageSize);
}

} // namespace os
} // namespace vx
