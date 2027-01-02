#--------------------------------------------------------------------
# vertex/base/string
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    character.hpp
    cstring.hpp

    # Configuration
    _config/platform.hpp

    # Common building blocks
    _common/str_common.hpp
    _common/str_compiler_ops.hpp
    _common/str_ops.hpp

    # GCC backend
    _backends/gcc/caps.hpp
    _backends/gcc/intrinsics.hpp
    _backends/gcc/str_ops.hpp

    # MSVC backend
    _backends/msvc/caps.hpp
    _backends/msvc/intrinsics.hpp
    _backends/msvc/str_ops.hpp

    # Generic backend
    _backends/generic/str_ops.hpp
)
