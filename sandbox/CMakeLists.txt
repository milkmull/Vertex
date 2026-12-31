#--------------------------------------------------------------------
# Sandbox
#
# A scratch executable for trying out Vertex.
#--------------------------------------------------------------------

add_executable(Sandbox
    include/sandbox/sandbox.hpp
    src/sandbox.cpp
)

target_include_directories(Sandbox PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(Sandbox PRIVATE Vertex)

vx_disable_math_errno(Sandbox)
vx_create_source_groups(Sandbox "${CMAKE_CURRENT_SOURCE_DIR}")
vx_copy_shared_library(Sandbox)

# Use the GUI subsystem (WinMain entry point, no console)
if(WIN32 AND VX_GUI_APP)
    target_link_options(Sandbox PRIVATE "/SUBSYSTEM:WINDOWS")
endif()
