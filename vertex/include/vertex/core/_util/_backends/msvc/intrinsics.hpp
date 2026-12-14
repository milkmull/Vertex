#pragma once

#include "vertex/core/_term/_backends/msvc/caps.hpp"

// <intrin.h> is only needed for __fastfail, so it is only included when the
// capability is set (it is not pulled in on versions that would take the abort
// fallback). No #pragma intrinsic: __fastfail exists only as an intrinsic, so
// the compiler always expands it inline.
#if defined(VX_DETAIL_TERM_MSVC_HAVE_FASTFAIL)

    #include <intrin.h>
    #define VX_DETAIL_TERM_MSVC_FASTFAIL(code) __fastfail(static_cast<unsigned int>(code))

#endif
