#--------------------------------------------------------------------
# vertex_impl/cpu
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    barrier.cpp
)

add_subdirectory(atomic)
