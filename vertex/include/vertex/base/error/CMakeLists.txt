#--------------------------------------------------------------------
# vertex/base/error
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    assert.hpp
    error_code.hpp
    error_result.hpp
    expected.hpp
    fail_fast.hpp
    return_macros.hpp
    verify.hpp
)

add_subdirectory(_fail_fast)
