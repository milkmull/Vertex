
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/src/vertex_impl/cpu
file(GLOB VX_CPU_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/fence.cpp"
)

target_sources(Vertex PRIVATE ${VX_CPU_SOURCE_FILES})

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/atomic")

