#--------------------------------------------------------------------
# Tests
#--------------------------------------------------------------------

# Shared include directory, so tests can include "vertex_test/..."
add_library(vertex_test_interface INTERFACE)
target_include_directories(vertex_test_interface INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")

# vx_add_test(<target> <folder> <source>...)
# FOLDER is the path shown in IDEs, below "Tests".
function(vx_add_test TARGET FOLDER)

    add_executable(${TARGET} ${ARGN})
    source_group("" FILES ${ARGN})
    set_target_properties(${TARGET} PROPERTIES FOLDER "Tests/${FOLDER}")

    vx_enable_warnings(${TARGET})
    vx_disable_math_errno(${TARGET})
    vx_hide_symbols(${TARGET})

    target_link_libraries(${TARGET} PRIVATE Vertex vertex_test_interface)
    target_compile_definitions(${TARGET} PRIVATE VX_TESTING)

    vx_copy_shared_library(${TARGET})

endfunction()

#--------------------------------------------------------------------
# Modules
#--------------------------------------------------------------------

add_subdirectory(src/vertex_test/config)
add_subdirectory(src/vertex_test/base)
add_subdirectory(src/vertex_test/cpu)
add_subdirectory(src/vertex_test/os)
#add_subdirectory(src/vertex_test/os_old)
add_subdirectory(src/vertex_test/std)
#add_subdirectory(src/vertex_test/util)
#add_subdirectory(src/vertex_test/math)
