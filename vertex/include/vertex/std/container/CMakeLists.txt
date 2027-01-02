#--------------------------------------------------------------------
# vertex/std/container
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _common/pointer_iterator.hpp
    _common/compressed_pair.hpp
    _common/dynamic_array_base.hpp
    _common/static_array_base.hpp
    _common/static_table_base.hpp
    array.hpp
    bitset.hpp
    span.hpp
    growth_policy.hpp
    vector.hpp
    static_vector.hpp
    static_map.hpp
    static_set.hpp
    list.hpp
    forward_list.hpp
    hash_map.hpp
    hash_set.hpp
)

add_subdirectory(_hash)
