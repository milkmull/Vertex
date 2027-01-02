#pragma once

#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/config/attributes.hpp"

#define VX_RET_IF_UL(cond, ret) \
    do \
    { \
        if (VX_UNLIKELY(cond)) \
        { \
            return (ret); \
        } \
    } while (false)

#define VX_RET_ERR_IF(cond, ec) \
    VX_RET_IF_UL((cond), ::vx::error{ ec })

// keeps the type of e
#define VX_RET_UNEXPECTED_IF(cond, e) \
    VX_RET_IF_UL((cond), ::vx::make_unexpected(e))

// makes a vx::error, without the native code
#define VX_RET_UNEXPECTED_ERR_IF(cond, ec) \
    VX_RET_UNEXPECTED_IF((cond), ::vx::error{ ec })
