#pragma once

#include <cassert>

#include "vertex/config/build.hpp"

//=============================================================================
// Assert
//=============================================================================

#if (defined(VX_DEBUG) && VX_DEBUG) && defined(assert)
    #define VX_ASSERT(x) assert(x)
#else
    #define VX_ASSERT(x)
#endif
