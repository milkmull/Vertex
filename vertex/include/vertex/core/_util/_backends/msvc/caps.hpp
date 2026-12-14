#pragma once

// __fastfail: declared in <intrin.h>, and it exists only as a compiler
// intrinsic. There is no CRT function behind it, so it cannot be forward
// declared on a compiler that lacks it (the call would compile and then fail to
// link). platform.hpp only selects this backend when neither __clang__ nor
// __GNUC__ is defined, so clang-cl (which also defines _MSC_VER) takes the gcc
// backend and __builtin_trap instead. The version gate is deliberately
// conservative: VS 2015 (_MSC_VER 1900) is known to have it, and older versions
// fall back to abort. Lower it if you have confirmed an earlier version.
#if defined(_MSC_VER) && _MSC_VER >= 1900
    #define VX_DETAIL_TERM_MSVC_HAVE_FASTFAIL 1
#endif
