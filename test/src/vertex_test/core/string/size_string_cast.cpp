// Code size of the common string conversions. This is compiled, not run: every function
// has one call, so the size of the function and of what it uses is what that call costs.
//
// MSVC, in a developer prompt in the root of the repository:
//
//     cl /nologo /c /O2 /DNDEBUG /EHsc /std:c++17 /Ivertex/include test/src/vertex_test/core/string/size_string_cast.cpp
//     dumpbin /headers size_string_cast.obj | findstr /C:"size of raw data" /C:"COMDAT; sym"
//
// GCC and Clang:
//
//     g++ -c -O2 -DNDEBUG -std=c++17 -Ivertex/include test/src/vertex_test/core/string/size_string_cast.cpp
//     nm -S -C --size-sort size_string_cast.o

#include <cstddef>

#include "vertex/config/attributes.hpp"
#include "vertex/core/string/string.hpp"
#include "vertex/core/string/string_cast.hpp"

namespace size_of {

namespace str = vx::str;

// how many characters the result has
VX_NO_INLINE size_t count_to_wide(const char* s, size_t n)
{
    return str::transcode_size<wchar_t>(s, n);
}

VX_NO_INLINE size_t count_to_narrow(const wchar_t* s, size_t n)
{
    return str::transcode_size<char>(s, n);
}

// into a buffer, like a path for a function of the system
VX_NO_INLINE bool buffer_to_wide(const char* s, wchar_t* out, size_t n)
{
    return str::string_cast(s, out, n).complete;
}

VX_NO_INLINE bool buffer_to_narrow(const wchar_t* s, char* out, size_t n)
{
    return str::string_cast(s, out, n).complete;
}

// into a new string
VX_NO_INLINE vx::expected<vx::wstring, vx::error> string_to_wide(const vx::string& s)
{
    return str::string_cast<vx::wstring>(s);
}

VX_NO_INLINE vx::expected<vx::string, vx::error> string_to_narrow(const vx::wstring& s)
{
    return str::string_cast<vx::string>(s);
}

} // namespace size_of
