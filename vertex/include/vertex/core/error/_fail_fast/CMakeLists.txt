#--------------------------------------------------------------------
# vertex/core/error/_fail_fast
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    # Configuration
    _config/platform.hpp

    # Common building blocks
    _common/types.hpp
    _common/fail_fast_ops.hpp

    # GCC backend
    _backends/gcc/fail_fast_ops.hpp

    # MSVC backend
    _backends/msvc/fail_fast_ops.hpp
)
