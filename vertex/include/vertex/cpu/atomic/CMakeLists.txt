
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/cpu/atomic
file(GLOB VX_CPU_ATOMIC_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/_caps/arch/msvc_x86.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_caps/arch/msvc_arm.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_caps/platform/gcc_atomic.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_caps/platform/windows.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_caps/emulated.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_config/compiler_barrier.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/interlocked.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/capabilities.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_emulation/lock_pool.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/memory_order.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lock_free.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/storage_traits.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/arch/msvc_x86.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/arch/msvc_arm.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/platform/gcc_atomic.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/platform/windows.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/emulated.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/fence_arch_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_fence/fence_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fence.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/arch/msvc_x86.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/arch/msvc_arm.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/platform/windows.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/emulated.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/cas_based.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/extending_cas_based_arithmetic.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/core_arch_ops_fwd.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/core_arch_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/core_ops_fwd.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_core_ops/core_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/operations.hpp"
)

target_sources(Vertex PRIVATE ${VX_CPU_ATOMIC_HEADER_FILES})
