
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/src/vertex_impl/cpu
file(GLOB VX_CPU_SOURCE_FILES
)

target_sources(Vertex PRIVATE ${VX_CPU_SOURCE_FILES})

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/atomic")

