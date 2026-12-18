#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/termination.hpp"

#define VX_FATAL() \
    do \
    { \
        ::vx::term::fail_fast(); \
        VX_UNREACHABLE(); \
    } while (0)

#define VX_VERIFY(cond) \
    do \
    { \
        if (VX_UNLIKELY(!(cond))) \
        { \
            VX_FATAL(); \
        } \
        VX_ASSUME(cond); \
    } while (0)
