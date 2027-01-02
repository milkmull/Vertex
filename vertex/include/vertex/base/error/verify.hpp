#pragma once

#include "vertex/base/error/fail_fast.hpp"
#include "vertex/config/attributes.hpp"

#define VX_FATAL() \
    do \
    { \
        ::vx::err::fail_fast(); \
        VX_UNREACHABLE(); \
    } while (0)

#define VX_VERIFY(cond) \
    do \
    { \
        const bool vx_verify_ok = !!(cond); \
        if (VX_UNLIKELY(!vx_verify_ok)) \
        { \
            VX_FATAL(); \
        } \
        VX_ASSUME(vx_verify_ok); \
    } while (0)
