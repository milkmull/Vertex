#--------------------------------------------------------------------
# vertex/std
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    # Base utilities
    type_traits.hpp
    limits.hpp
    util.hpp

    # Bit
    bit/bit.hpp
    bit/endian.hpp

    # Algorithm
    algorithm/_priv/range_helpers.hpp
    algorithm/_priv/temp_buffer.hpp
    algorithm/minmax.hpp
    algorithm/lifetime.hpp
    algorithm/fill.hpp
    algorithm/copy_move.hpp
    algorithm/compare.hpp
    algorithm/search.hpp
    algorithm/transform.hpp
    algorithm/mutate.hpp
    algorithm/binary_search.hpp
    algorithm/partition.hpp
    algorithm/heap.hpp
    algorithm/sort.hpp
    algorithm/merge.hpp
    algorithm/set_ops.hpp
    algorithm/permutation.hpp
    algorithm/numeric.hpp

    # Error
    error/error_code.hpp

    # Memory
    memory/memory.hpp
    memory/allocator.hpp
    memory/deleter.hpp
    memory/_priv/memory_base.hpp
    memory/_priv/memory_core.hpp

    # Iterators
    iterator/iterator.hpp
    iterator/_priv/pointer_iterator.hpp

    # Strings
    string/char_traits.hpp

    # UTF
    utf/utf.hpp

    # Atomic
    atomic/memory_order.hpp
    atomic/fence.hpp
    atomic/atomic.hpp

    # SIMD
    _simd/min_max.hpp
    _simd/simd_algorithms.hpp
)
