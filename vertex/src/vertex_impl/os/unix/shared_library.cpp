#include "vertex/os/shared_library.hpp"
#include "vertex/base/string/cstring.hpp"
#include "vertex_impl/os/failure.hpp"

#include <dlfcn.h>
#include <unistd.h>

namespace vx {
namespace os {
namespace shared_library {

success_info load(native_handle& h, native_cstring lib)
{
    initialize_handle(h);

    if (!lib)
    {
        // dlopen would return the main program, but Windows has no equivalent
        return fail_with(err::invalid_argument);
    }

    h = ::dlopen(lib, RTLD_LAZY | RTLD_LOCAL);

    if (!is_valid_handle(h))
    {
        // dlopen only describes its errors as text (dlerror), so there is no native code.
        // A name without a '/' is searched for, and then not being found is by far the
        // most likely reason.
        const bool missing = !str::find_char(lib, '/') || ::access(lib, F_OK) != 0;
        return fail_with(missing ? err::resource_not_found : err::failed);
    }

    return success_info{};
}

void free(native_handle h)
{
    if (is_valid_handle(h))
    {
        ::dlclose(h);
    }
}

native_symbol get_symbol(native_handle h, const char* symbol_name)
{
    return ::dlsym(h, symbol_name);
}

} // namespace shared_library
} // namespace os
} // namespace vx
