#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/cpu/atomic
file(GLOB VX_CPU_ATOMIC_HEADER_FILES
    # Configuration
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/compiler_barrier.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/interlocked.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/capabilities.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/thread_sanitizer.hpp"

    # Common building blocks
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/cas_based_core_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/extending_cas_based_arithmetic.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/core_ops_fwd.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/core_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/core_arch_ops_fwd.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/core_arch_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/fence_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/fence_arch_ops.hpp"

    # GCC aarch64 backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc_aarch64/caps.hpp"

    # GCC atomic backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc_atomic/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc_atomic/fence.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc_atomic/core_ops.hpp"

    # MSVC x86 backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_x86/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_x86/fence.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_x86/core_ops.hpp"

    # MSVC ARM backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_arm/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_arm/fence.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_arm/core_ops.hpp"

    # Windows backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/windows/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/windows/fence.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/windows/core_ops.hpp"

    # Emulated backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/emulated/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/emulated/fence.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/emulated/core_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/emulated/lock_pool.hpp"

    # Public headers
    "${CMAKE_CURRENT_SOURCE_DIR}/memory_order.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lock_free.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/storage_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fence.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/operations.hpp"
)

target_sources(Vertex PRIVATE ${VX_CPU_ATOMIC_HEADER_FILES})
