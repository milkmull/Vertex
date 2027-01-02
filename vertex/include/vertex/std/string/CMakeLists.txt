#--------------------------------------------------------------------
# vertex/std/string
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    cstring_view.hpp
    search.hpp
    string_compare.hpp
    string_modify.hpp
    string_utils.hpp
    string_view.hpp
    _common/str_bounds.hpp
    _common/str_access.hpp
    _common/str_operators.hpp
    _common/char_ranges.hpp
    string_cast.hpp
    temporary_string.hpp
    transcode.hpp
    string.hpp
    static_string.hpp
)
