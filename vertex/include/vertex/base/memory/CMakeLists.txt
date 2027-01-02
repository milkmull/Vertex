#--------------------------------------------------------------------
# vertex/base/memory
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    addressof.hpp
    aligned_storage.hpp
    launder.hpp
    object_lifetime.hpp
    offsetof.hpp
    reorder.hpp
    variant_storage.hpp

    # Configuration
    _config/platform.hpp

    # Common building blocks
    _common/mem_compiler_ops.hpp
    _common/mem_ops.hpp

    # GCC backend
    _backends/gcc/caps.hpp
    _backends/gcc/intrinsics.hpp
    _backends/gcc/mem_ops.hpp

    # MSVC backend
    _backends/msvc/caps.hpp
    _backends/msvc/intrinsics.hpp
    _backends/msvc/mem_ops.hpp

    # Generic backend
    _backends/generic/mem_ops.hpp
)
