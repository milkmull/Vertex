#include "vertex/os/shared_library.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/native_string.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {
namespace shared_library {

success_info load(native_handle& h, native_cstring lib)
{
    h = ::LoadLibraryW(lib);

    if (!is_valid_handle(h))
    {
        return fail();
    }

    return success_info{};
}

void free(native_handle h)
{
    ::FreeLibrary(reinterpret_cast<HMODULE>(h));
}

native_symbol get_symbol(native_handle h, const char* symbol_name)
{
    return reinterpret_cast<native_symbol>(::GetProcAddress(reinterpret_cast<HMODULE>(h), symbol_name));
}

} // namespace shared_library
} // namespace os
} // namespace vx
