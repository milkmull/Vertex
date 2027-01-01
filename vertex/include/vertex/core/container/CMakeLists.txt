#--------------------------------------------------------------------
# vertex/core/container
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _common/pointer_iterator.hpp
    _common/compressed_pair.hpp
    _common/dynamic_array_base.hpp
    _common/flat_hash_table.hpp
    _common/hash_common.hpp
    _common/hash_group.hpp
    _common/hash_table_base.hpp
    _common/node_hash_table.hpp
    _common/static_array_base.hpp
    array.hpp
    bitset.hpp
    span.hpp
    growth_policy.hpp
    vector.hpp
    static_vector.hpp
    list.hpp
    forward_list.hpp
    hash_map.hpp
    hash_set.hpp
)
