#--------------------------------------------------------------------
# vertex/cpu
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    # Configuration
    _config/platform.hpp

    # Common building blocks
    _common/barrier_ops.hpp
    _common/optimizer_ops.hpp
    _common/pause_ops.hpp

    # Generic backend (unknown compilers)
    _backends/generic/barrier.hpp
    _backends/generic/optimizer.hpp
    _backends/generic/pause.hpp

    # GCC and Clang backends
    _backends/gcc/barrier.hpp
    _backends/gcc/optimizer.hpp
    _backends/gcc/pause.hpp
    _backends/gcc_x86/barrier.hpp
    _backends/gcc_x86/optimizer.hpp
    _backends/gcc_x86/pause.hpp
    _backends/gcc_arm/barrier.hpp
    _backends/gcc_arm/optimizer.hpp
    _backends/gcc_arm/pause.hpp
    _backends/gcc_ppc/barrier.hpp
    _backends/gcc_ppc/optimizer.hpp
    _backends/gcc_ppc/pause.hpp
    _backends/gcc_riscv/barrier.hpp
    _backends/gcc_riscv/optimizer.hpp
    _backends/gcc_riscv/pause.hpp

    # MSVC backends
    _backends/msvc/barrier.hpp
    _backends/msvc/optimizer.hpp
    _backends/msvc/pause.hpp
    _backends/msvc_x86/barrier.hpp
    _backends/msvc_x86/optimizer.hpp
    _backends/msvc_x86/pause.hpp
    _backends/msvc_arm/barrier.hpp
    _backends/msvc_arm/optimizer.hpp
    _backends/msvc_arm/pause.hpp

    # Public headers
    barrier.hpp
    cache.hpp
    endian.hpp
    optimizer.hpp
    pause.hpp
)

add_subdirectory(atomic)
