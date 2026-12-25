#--------------------------------------------------------------------
# Header files for vertex/include/vertex/core/_traits
#--------------------------------------------------------------------

set(VX_CORE_TRAITS_HEADER_FILES

    "${CMAKE_CURRENT_SOURCE_DIR}/_config/intrinsics.hpp"

    #----------------------------------------------------------------
    # Foundation and metaprogramming helpers
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/integral_constant.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/bool_constant.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/type_identity.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/make_void.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/conditional.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/index_sequence.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/enable_if.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/conjunction.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/disjunction.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/negation.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/declval.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/nonesuch.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_detected.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/result_types.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/first.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_one_of.hpp"

    #----------------------------------------------------------------
    # Primary type categories
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/is_void.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_null_pointer.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_integral.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_floating_point.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_array.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_enum.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_union.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_class.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_function.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_pointer.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_lvalue_reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_rvalue_reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_member_object_pointer.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_member_function_pointer.hpp"

    # Additional categories
    "${CMAKE_CURRENT_SOURCE_DIR}/is_boolean.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_character.hpp"

    #----------------------------------------------------------------
    # Composite type categories
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/is_reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_member_pointer.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_arithmetic.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_fundamental.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_object.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_scalar.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_compound.hpp"

    #----------------------------------------------------------------
    # Type properties
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/is_const.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_volatile.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_signed.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_unsigned.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_copyable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_standard_layout.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_pod.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_empty.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_polymorphic.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_abstract.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_final.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_complete.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_complete_or_exempt.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_bounded_array.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_unbounded_array.hpp"

    #----------------------------------------------------------------
    # Supported operations
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/is_constructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_constructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_constructible.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/is_default_constructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_default_constructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_default_constructible.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/is_copy_constructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_copy_constructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_copy_constructible.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/is_move_constructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_move_constructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_move_constructible.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/is_assignable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_assignable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_assignable.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/is_copy_assignable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_copy_assignable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_copy_assignable.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/is_move_assignable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_move_assignable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_move_assignable.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/is_destructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_trivially_destructible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_destructible.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/has_virtual_destructor.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/is_swappable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_swappable_with.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_swappable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_swappable_with.hpp"

    #----------------------------------------------------------------
    # Type relationships
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/is_same.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_base_of.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_convertible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_convertible.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_invocable.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nothrow_invocable.hpp"

    #----------------------------------------------------------------
    # Property queries
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/alignment_of.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/rank.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/extent.hpp"

    #----------------------------------------------------------------
    # Transformations: const / volatile
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/remove_const.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/remove_volatile.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/remove_cv.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/add_const.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/add_volatile.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/add_cv.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/copy_cv.hpp"

    #----------------------------------------------------------------
    # Transformations: references
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/remove_reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/remove_cv_ref.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/add_reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/add_lvalue_reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/add_rvalue_reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/copy_reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/copy_cv_ref.hpp"

    #----------------------------------------------------------------
    # Transformations: pointers and arrays
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/remove_pointer.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/add_pointer.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/remove_extent.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/remove_all_extents.hpp"

    #----------------------------------------------------------------
    # Transformations: sign and size
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/integer_by_size.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/make_signed.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/make_unsigned.hpp"

    #----------------------------------------------------------------
    # Transformations: other
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/decay.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/common_type.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/underlying_type.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/unwrap_enum.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/invoke_result.hpp"

    #----------------------------------------------------------------
    # Container
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/value_type.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/iterator_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/range_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/size_data.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_character_iterator.hpp"

    #----------------------------------------------------------------
    # Helpers
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/trivial_copy.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memcmp_equal.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memcmp_lexicographical.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memset_fill.hpp"

    #----------------------------------------------------------------
    # Macros
    #----------------------------------------------------------------
    "${CMAKE_CURRENT_SOURCE_DIR}/strip.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/requires.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_TRAITS_HEADER_FILES})
