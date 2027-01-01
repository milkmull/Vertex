#--------------------------------------------------------------------
# vertex/core/algorithm
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _common/copy_if_scalar.hpp
    _common/heap_pop_to.hpp
    _common/heap_sift_down.hpp
    _common/heap_sift_up.hpp
    _common/make_heap_impl.hpp
    _common/merge_adaptive.hpp
    _common/plain_enum.hpp
    _common/sort_heap_impl.hpp
    _common/memcmp_lexicographical.hpp
    _common/memcmp_equal.hpp
    _common/memset_fill.hpp
    _common/trivial_copy.hpp
    _common/temp_buffer.hpp
    binary_search.hpp
    compare.hpp
    copy.hpp
    fill.hpp
    find.hpp
    heap.hpp
    lifetime.hpp
    merge.hpp
    min_max.hpp
    minmax.hpp
    numeric.hpp
    partition.hpp
    permutation.hpp
    remove.hpp
    reorder.hpp
    shift.hpp
    sort.hpp
    transform.hpp
)
