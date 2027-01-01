// Code size of the common string conversions. This is compiled, not run: every function
// has one call, so the size of the function and of what it uses is what that call costs.
//
//     python test/size.py test/src/vertex_test/core/string/size_string_cast.cpp
//     python test/size.py test/src/vertex_test/core/string/size_string_cast.cpp HEAD
//
// The second compares with the last commit.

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
