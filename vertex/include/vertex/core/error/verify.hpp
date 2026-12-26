#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/fail_fast.hpp"

#define VX_FATAL() \
    do \
    { \
        ::vx::err::fail_fast(); \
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
