#pragma once

#include "vertex/core/_cstr/_backends/generic/cstr_ops.hpp"
#include "vertex/core/_cstr/_common/cstr_compiler_ops.hpp"

namespace vx {
namespace cstr {
namespace detail {

struct generic_ops : public cstr_ops_generic
{};

struct cstr_ops : public cstr_compiler_ops<generic_ops>
{};

} // namespace detail
} // namespace cstr
} // namespace vx
