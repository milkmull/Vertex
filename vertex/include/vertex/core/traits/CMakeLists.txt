#--------------------------------------------------------------------
# vertex/core/traits
#--------------------------------------------------------------------

#--------------------------------------------------------------------
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _config/intrinsics.hpp
    _common/invoke_helpers.hpp

    # Foundation and metaprogramming helpers
    integral_constant.hpp
    bool_constant.hpp
    type_identity.hpp
    make_void.hpp
    conditional.hpp
    index_sequence.hpp
    enable_if.hpp
    conjunction.hpp
    disjunction.hpp
    negation.hpp
    declval.hpp
    nonesuch.hpp
    is_detected.hpp
    result_types.hpp
    first.hpp
    is_one_of.hpp

    # Primary type categories
    is_void.hpp
    is_null_pointer.hpp
    is_integral.hpp
    is_floating_point.hpp
    is_array.hpp
    is_enum.hpp
    is_union.hpp
    is_class.hpp
    is_function.hpp
    is_pointer.hpp
    is_lvalue_reference.hpp
    is_rvalue_reference.hpp
    is_member_object_pointer.hpp
    is_member_function_pointer.hpp

    # Additional categories
    is_boolean.hpp
    is_character.hpp

    # Composite type categories
    is_reference.hpp
    is_member_pointer.hpp
    is_arithmetic.hpp
    is_fundamental.hpp
    is_object.hpp
    is_scalar.hpp
    is_compound.hpp

    # Type properties
    is_const.hpp
    is_volatile.hpp
    is_signed.hpp
    is_unsigned.hpp
    is_trivially_copyable.hpp
    is_standard_layout.hpp
    is_pod.hpp
    is_aggregate.hpp
    is_empty.hpp
    is_polymorphic.hpp
    is_abstract.hpp
    is_final.hpp
    is_complete.hpp
    is_complete_or_exempt.hpp
    is_bounded_array.hpp
    is_unbounded_array.hpp

    # Supported operations
    is_constructible.hpp
    is_trivially_constructible.hpp
    is_nothrow_constructible.hpp

    is_default_constructible.hpp
    is_trivially_default_constructible.hpp
    is_nothrow_default_constructible.hpp

    is_copy_constructible.hpp
    is_trivially_copy_constructible.hpp
    is_nothrow_copy_constructible.hpp

    is_move_constructible.hpp
    is_trivially_move_constructible.hpp
    is_nothrow_move_constructible.hpp

    is_assignable.hpp
    is_trivially_assignable.hpp
    is_nothrow_assignable.hpp

    is_copy_assignable.hpp
    is_trivially_copy_assignable.hpp
    is_nothrow_copy_assignable.hpp

    is_move_assignable.hpp
    is_trivially_move_assignable.hpp
    is_nothrow_move_assignable.hpp

    is_destructible.hpp
    is_trivially_destructible.hpp
    is_nothrow_destructible.hpp

    has_virtual_destructor.hpp

    is_swappable.hpp
    is_swappable_with.hpp
    is_nothrow_swappable.hpp
    is_nothrow_swappable_with.hpp

    # Type relationships
    is_same.hpp
    is_base_of.hpp
    is_convertible.hpp
    is_nothrow_convertible.hpp
    is_invocable.hpp
    is_nothrow_invocable.hpp

    # Evaluation context
    is_constant_evaluated.hpp

    # Property queries
    alignment_of.hpp
    rank.hpp
    extent.hpp

    # Transformations: const / volatile
    remove_const.hpp
    remove_volatile.hpp
    remove_cv.hpp
    add_const.hpp
    add_volatile.hpp
    add_cv.hpp
    copy_cv.hpp

    # Transformations: references
    remove_reference.hpp
    remove_cv_ref.hpp
    add_reference.hpp
    add_lvalue_reference.hpp
    add_rvalue_reference.hpp
    copy_reference.hpp
    copy_cv_ref.hpp

    # Transformations: pointers and arrays
    remove_pointer.hpp
    add_pointer.hpp
    remove_extent.hpp
    remove_all_extents.hpp

    # Transformations: sign and size
    integer_by_size.hpp
    make_signed.hpp
    make_unsigned.hpp

    # Transformations: other
    decay.hpp
    common_type.hpp
    underlying_type.hpp
    unwrap_enum.hpp
    invoke_result.hpp

    # Container
    value_type.hpp
    iterator_traits.hpp
    reference_traits.hpp
    range_traits.hpp
    is_character_iterator.hpp
    hash_traits.hpp
    string_traits.hpp

    # Macros
    strip.hpp
    requires.hpp
)
