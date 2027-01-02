#--------------------------------------------------------------------
# vertex/base/bit
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    # Configuration
    _config/platform.hpp

    # Common building blocks
    _common/bit_compiler_ops.hpp
    _common/bit_ops.hpp

    # GCC backend
    _backends/gcc/caps.hpp
    _backends/gcc/intrinsics.hpp
    _backends/gcc/bit_ops.hpp

    # MSVC backend
    _backends/msvc/caps.hpp
    _backends/msvc/intrinsics.hpp
    _backends/msvc/bit_ops.hpp

    # Generic backend
    _backends/generic/bit_ops.hpp
)
