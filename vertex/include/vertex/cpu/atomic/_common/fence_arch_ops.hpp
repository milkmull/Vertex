#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

#if defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)
    #include VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER(fence)
#else
    #include "vertex/cpu/atomic/_backends/emulated/fence.hpp"
#endif
