#pragma once

#include "vertex/core/_term/_backends/gcc/caps.hpp"

#if defined(VX_DETAIL_TERM_GCC_HAVE_TRAP)
    #define VX_DETAIL_TERM_GCC_TRAP(code) (static_cast<void>(code), __builtin_trap())
#endif
