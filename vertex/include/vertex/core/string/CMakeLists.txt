#--------------------------------------------------------------------
# vertex/core/string
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    character.hpp
    cstring.hpp
    cstring_view.hpp
    search.hpp
    string_compare.hpp
    string_modify.hpp
    string_utils.hpp
    string_view.hpp
    _common/str_bounds.hpp
    _common/str_access.hpp
    _common/str_common.hpp
    _common/str_operators.hpp
    _common/char_ranges.hpp
    string_cast.hpp
    transcode.hpp
    string.hpp
    static_string.hpp

    # Configuration
    _config/platform.hpp

    # Common building blocks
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
