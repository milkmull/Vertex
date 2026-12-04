
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/cpu/atomic
file(GLOB VX_CPU_ATOMIC_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/platform.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memory_order.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lock_free.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/storage.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lock_pool.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_caps/emulated.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/capabilities.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/emulated.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/fence_arch_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/fence_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fence.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/emulated.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/core_arch_ops_fwd.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/core_arch_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/core_ops_fwd.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/core_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core_ops.hpp"
)

target_sources(Vertex PRIVATE ${VX_CPU_ATOMIC_HEADER_FILES})
