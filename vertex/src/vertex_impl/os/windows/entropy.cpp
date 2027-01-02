#include "vertex/base/limits.hpp"
#include "vertex/base/min_max.hpp"
#include "vertex/base/error/assert.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/native_string.hpp"
#include "vertex/os/shared_library.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/scoped.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

// Primary: CNG (Vista+, system-preferred RNG flag needs Win7+)
using BCryptGenRandom_t = LONG(WINAPI*)(
    void* hAlgorithm,
    PUCHAR pbBuffer,
    ULONG cbBuffer,
    ULONG dwFlags);

// Fallback: RtlGenRandom, exported as SystemFunction036 from advapi32.dll
using RtlGenRandom_t = BOOLEAN(WINAPI*)(
    PVOID RandomBuffer,
    ULONG RandomBufferLength);

#if !defined(BCRYPT_USE_SYSTEM_PREFERRED_RNG)
    #define BCRYPT_USE_SYSTEM_PREFERRED_RNG 0x00000002
#endif

namespace {

// Resolves exactly one backend at construction. RtlGenRandom is only
// considered if CNG is unavailable (DLL or export missing); once a backend
// is selected it is never swapped out on a runtime failure.
struct entropy_tools
{
    scoped_library library;
    BCryptGenRandom_t BCryptGenRandom = nullptr;
    RtlGenRandom_t RtlGenRandom = nullptr;

    entropy_tools()
    {
        if (!try_bcrypt())
        {
            try_rtl();
        }
    }

    bool available() const noexcept
    {
        return BCryptGenRandom != nullptr || RtlGenRandom != nullptr;
    }

    error_info fill(uint8_t* bytes, ULONG count) const noexcept
    {
        if (BCryptGenRandom != nullptr)
        {
            const LONG status = BCryptGenRandom(
                nullptr,
                reinterpret_cast<PUCHAR>(bytes),
                count,
                BCRYPT_USE_SYSTEM_PREFERRED_RNG);

            if (!windows::nt_success(status))
            {
                // BCryptGenRandom does not set GetLastError, so the NTSTATUS itself
                // is the native code. It is not a Win32 error code, so the formatted
                // text for it is not meaningful.
                return error_info(err::system_error, static_cast<native_error>(status));
            }

            return error_info{};
        }

        VX_ASSERT(RtlGenRandom);
        if (RtlGenRandom(bytes, count) == FALSE)
        {
            return fail();
        }

        return error_info{};
    }

private:

    bool try_bcrypt()
    {
        if (!load(library, VX_OS_NATIVE_LITERAL("bcrypt.dll")))
        {
            return false;
        }

        BCryptGenRandom = get_symbol<BCryptGenRandom_t>(library, "BCryptGenRandom");
        if (BCryptGenRandom == nullptr)
        {
            library.close();
            return false;
        }

        // Capability probe: Vista exports BCryptGenRandom but rejects
        // BCRYPT_USE_SYSTEM_PREFERRED_RNG with a null algorithm handle.
        uint8_t probe = 0;
        if (!windows::nt_success(BCryptGenRandom(
                nullptr,
                &probe,
                1,
                BCRYPT_USE_SYSTEM_PREFERRED_RNG)))
        {
            BCryptGenRandom = nullptr;
            library.close();
            return false;
        }

        return true;
    }

    bool try_rtl()
    {
        if (!load(library, VX_OS_NATIVE_LITERAL("advapi32.dll")))
        {
            return false;
        }

        RtlGenRandom = get_symbol<RtlGenRandom_t>(library, "SystemFunction036");
        if (RtlGenRandom == nullptr)
        {
            library.close();
            return false;
        }

        return true;
    }
};

} // namespace

static entropy_tools& get_entropy_tools() noexcept
{
    static entropy_tools tools;
    return tools;
}

success_info get_entropy(uint8_t* bytes, size_t count)
{
    VX_ASSERT(bytes != nullptr);

    if (count == 0)
    {
        return success_info{};
    }

    const auto& tools = get_entropy_tools();
    if (!tools.available())
    {
        return err::unsupported_operation;
    }

    constexpr size_t max_chunk = static_cast<size_t>(MAXDWORD);

    while (count != 0)
    {
        const ULONG chunk = static_cast<ULONG>(vx::min(count, max_chunk));

        if (const error_info e = tools.fill(bytes, chunk))
        {
            return e;
        }

        bytes += chunk;
        count -= chunk;
    }

    return success_info{};
}

} // namespace os
} // namespace vx
