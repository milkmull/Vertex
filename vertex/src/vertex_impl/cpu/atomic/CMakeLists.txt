
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/src/vertex_impl/cpu/atomic
file(GLOB VX_CPU_ATOMIC_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/lock_pool.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/emulated_fence_ops.cpp"
)

target_sources(Vertex PRIVATE ${VX_CPU_ATOMIC_SOURCE_FILES})
