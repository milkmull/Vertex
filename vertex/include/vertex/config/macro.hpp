#pragma once

//=============================================================================
// String and concatenation utilities
//=============================================================================

#define VX_PRIV_STRINGIFY(x) #x
#define VX_STRINGIFY(x)      VX_PRIV_STRINGIFY(x)

#define VX_PRIV_CONCAT(a, b) a##b
#define VX_CONCAT(a, b)      VX_PRIV_CONCAT(a, b)

//=============================================================================
// Bit and index utilities
//=============================================================================

#define VX_BIT(i) (1u << (i))

//=========================================================================
// Parameter Attributes
//=========================================================================

#define VX_UNUSED(x)         (static_cast<void>(x))
#define VX_EMPTY_STATEMENT() VX_UNUSED(0)
