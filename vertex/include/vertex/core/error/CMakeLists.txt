#--------------------------------------------------------------------
# vertex/core/error
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    assert.hpp
    error_code.hpp
    error_result.hpp
    expected.hpp
    fail_fast.hpp
    verify.hpp
    return_macros.hpp
)

add_subdirectory(_fail_fast)
