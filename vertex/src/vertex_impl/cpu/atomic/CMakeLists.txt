#--------------------------------------------------------------------
# vertex_impl/cpu/atomic
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    lock_pool.cpp
    emulated_fence_ops.cpp
)
