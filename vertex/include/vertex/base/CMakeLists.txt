#--------------------------------------------------------------------
# vertex/base
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    bit.hpp
    byte.hpp
    flags.hpp
    float.hpp
    hash.hpp
    hex.hpp
    limits.hpp
    math.hpp
    memory.hpp
    min_max.hpp
    requires.hpp
    scoped_enum.hpp
    type_traits.hpp
    types.hpp
    utility.hpp
)

add_subdirectory(bit)
add_subdirectory(error)
add_subdirectory(float)
add_subdirectory(math)
add_subdirectory(memory)
add_subdirectory(string)
add_subdirectory(time)
add_subdirectory(traits)
