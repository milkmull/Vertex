#--------------------------------------------------------------------
# vertex/cpu/atomic
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    # Configuration
    _config/platform.hpp
    _config/interlocked.hpp
    _config/capabilities.hpp
    _config/thread_sanitizer.hpp

    # Common building blocks
    _common/integral_conversions.hpp
    _common/core_ops_cas_based.hpp
    _common/extending_cas_based_arithmetic.hpp
    _common/core_ops_fwd.hpp
    _common/core_ops.hpp
    _common/core_arch_ops_fwd.hpp
    _common/core_arch_ops.hpp
    _common/fence_ops.hpp
    _common/fence_arch_ops.hpp

    # GCC aarch64 backend
    _backends/gcc_aarch64/caps.hpp
    _backends/gcc_aarch64/common.hpp
    _backends/gcc_aarch64/fence.hpp
    _backends/gcc_aarch64/core_ops.hpp

    # GCC atomic backend
    _backends/gcc_atomic/caps.hpp
    _backends/gcc_atomic/fence.hpp
    _backends/gcc_atomic/core_ops.hpp

    # MSVC x86 backend
    _backends/msvc_x86/caps.hpp
    _backends/msvc_x86/fence.hpp
    _backends/msvc_x86/core_ops.hpp

    # MSVC ARM backend
    _backends/msvc_arm/caps.hpp
    _backends/msvc_arm/fence.hpp
    _backends/msvc_arm/core_ops.hpp

    # Windows backend
    _backends/windows/caps.hpp
    _backends/windows/fence.hpp
    _backends/windows/core_ops.hpp

    # Emulated backend
    _backends/emulated/caps.hpp
    _backends/emulated/fence.hpp
    _backends/emulated/core_ops.hpp
    _backends/emulated/lock_pool.hpp

    # Public headers
    memory_order.hpp
    lock_free.hpp
    storage_traits.hpp
    fence.hpp
    operations.hpp
)
