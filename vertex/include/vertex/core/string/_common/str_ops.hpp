#pragma once

#include "vertex/core/string/_backends/generic/str_ops.hpp"
#include "vertex/core/string/_common/str_compiler_ops.hpp"

namespace vx {
namespace str {
namespace detail {

struct generic_ops : public str_ops_generic
{};

struct str_ops : public str_compiler_ops<generic_ops>
{};

} // namespace detail
} // namespace str
} // namespace vx
