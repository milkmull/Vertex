#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/error_code.hpp"
#include "vertex/core/error/expected.hpp"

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

#define VX_RET_UNEXPECTED_ERR_IF(cond, ec) \
    VX_RET_IF_UL((cond), ::vx::make_unexpected<::vx::error>(::vx::error{ ec }))
