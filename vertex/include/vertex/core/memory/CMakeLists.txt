#--------------------------------------------------------------------
# vertex/core/memory
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    to_address.hpp
    object_lifetime.hpp
    allocator_traits.hpp
    default_allocator.hpp
    aligned_allocator.hpp
)
