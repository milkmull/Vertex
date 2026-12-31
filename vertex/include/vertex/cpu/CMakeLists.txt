#--------------------------------------------------------------------
# vertex/cpu
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    endian.hpp
    cache_line.hpp
    pause.hpp
)

add_subdirectory(atomic)
