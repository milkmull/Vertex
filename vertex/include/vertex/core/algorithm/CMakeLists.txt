# Header files for vertex/include/vertex/core/algorithm

set(VX_CORE_ALGORITHM_HEADER_FILES

    "${CMAKE_CURRENT_SOURCE_DIR}/_common/heap_pop_to.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/heap_sift_down.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/heap_sift_up.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/make_heap_impl.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/merge_adaptive.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/plain_enum.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/sort_heap_impl.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/unwrap.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/memcmp_lexicographical.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/memcmp_equal.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/memset_fill.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/trivial_copy.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/temp_buffer.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/binary_search.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/compare.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/copy.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fill.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/find.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/heap.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lifetime.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/merge.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/min_max.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/minmax.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/numeric.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/partition.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/permutation.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/remove.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/reorder.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/shift.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/sort.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/transform.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_ALGORITHM_HEADER_FILES})
