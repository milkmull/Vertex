// Code size of format and scan. This is compiled, not run: a dozen or so calls
// like the ones in a typical program, which share the code for each kind of value.
//
//     python test/size.py test/src/vertex_test/core/format/size_format.cpp
//     python test/size.py test/src/vertex_test/core/format/size_format.cpp HEAD
//
// The second compares with the last commit.

#include "vertex/config/attributes.hpp"
#include "vertex/core/format/format.hpp"
#include "vertex/core/format/scan.hpp"

namespace size_of {

using namespace vx;

//==============================================================================
// format
//==============================================================================

VX_NO_INLINE size_t format_int(char* out, size_t size, int v)
{
    return fmt::format(out, size, "value {}", v).count;
}

VX_NO_INLINE size_t format_text_int(char* out, size_t size, const char* s, int v)
{
    return fmt::format(out, size, "{}: {}", s, v).count;
}

VX_NO_INLINE size_t format_spec(char* out, size_t size, unsigned v, string_view s)
{
    return fmt::format(out, size, "{:08x} {:>10}", v, s).count;
}

VX_NO_INLINE size_t format_floats(char* out, size_t size, double d, float f)
{
    return fmt::format(out, size, "{:.2f} {}", d, f).count;
}

VX_NO_INLINE size_t format_integers(char* out, size_t size, long long a, unsigned char b, short c)
{
    return fmt::format(out, size, "{} {} {}", a, b, c).count;
}

VX_NO_INLINE size_t format_others(char* out, size_t size, bool b, char c, void* p)
{
    return fmt::format(out, size, "{} {} {}", b, c, p).count;
}

VX_NO_INLINE string format_new_string(const string& s, size_t n)
{
    return fmt::format("[{}] {} of {}", s, n, "total");
}

VX_NO_INLINE size_t format_existing_string(string& out, int v)
{
    return fmt::format_string("{}", out, v).count;
}

//==============================================================================
// scan
//==============================================================================

VX_NO_INLINE size_t scan_int(string_view in, int& v)
{
    return fmt::scan_string(in, "{}", v).count;
}

VX_NO_INLINE size_t scan_text_double(string_view in, string_view& key, double& v)
{
    return fmt::scan_string(in, "{} = {}", key, v).count;
}

VX_NO_INLINE size_t scan_integers(string_view in, unsigned& a, long long& b, unsigned char& c)
{
    return fmt::scan_string(in, "{:x} {} {}", a, b, c).count;
}

VX_NO_INLINE size_t scan_others(string_view in, bool& b, char& c, void*& p)
{
    return fmt::scan_string(in, "{} {} {}", b, c, p).count;
}

} // namespace size_of
