#pragma once

//=============================================================================
// Foundation and metaprogramming helpers
//=============================================================================

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/traits/conjunction.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/disjunction.hpp"
#include "vertex/core/traits/enable_if.hpp"
#include "vertex/core/traits/first.hpp"
#include "vertex/core/traits/index_sequence.hpp"
#include "vertex/core/traits/integral_constant.hpp"
#include "vertex/core/traits/is_detected.hpp"
#include "vertex/core/traits/is_one_of.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/negation.hpp"
#include "vertex/core/traits/nonesuch.hpp"
#include "vertex/core/traits/result_types.hpp"
#include "vertex/core/traits/type_identity.hpp"

//=============================================================================
// Primary type categories
//=============================================================================

#include "vertex/core/traits/is_array.hpp"
#include "vertex/core/traits/is_class.hpp"
#include "vertex/core/traits/is_enum.hpp"
#include "vertex/core/traits/is_floating_point.hpp"
#include "vertex/core/traits/is_function.hpp"
#include "vertex/core/traits/is_integral.hpp"
#include "vertex/core/traits/is_lvalue_reference.hpp"
#include "vertex/core/traits/is_member_function_pointer.hpp"
#include "vertex/core/traits/is_member_object_pointer.hpp"
#include "vertex/core/traits/is_null_pointer.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/is_rvalue_reference.hpp"
#include "vertex/core/traits/is_union.hpp"
#include "vertex/core/traits/is_void.hpp"

// Additional categories

#include "vertex/core/traits/is_boolean.hpp"
#include "vertex/core/traits/is_character.hpp"

//=============================================================================
// Composite type categories
//=============================================================================

#include "vertex/core/traits/is_arithmetic.hpp"
#include "vertex/core/traits/is_compound.hpp"
#include "vertex/core/traits/is_fundamental.hpp"
#include "vertex/core/traits/is_member_pointer.hpp"
#include "vertex/core/traits/is_object.hpp"
#include "vertex/core/traits/is_reference.hpp"
#include "vertex/core/traits/is_scalar.hpp"

//=============================================================================
// Type properties
//=============================================================================

#include "vertex/core/traits/is_abstract.hpp"
#include "vertex/core/traits/is_bounded_array.hpp"
#include "vertex/core/traits/is_complete.hpp"
#include "vertex/core/traits/is_complete_or_exempt.hpp"
#include "vertex/core/traits/is_const.hpp"
#include "vertex/core/traits/is_aggregate.hpp"
#include "vertex/core/traits/is_empty.hpp"
#include "vertex/core/traits/is_final.hpp"
#include "vertex/core/traits/is_pod.hpp"
#include "vertex/core/traits/is_polymorphic.hpp"
#include "vertex/core/traits/is_signed.hpp"
#include "vertex/core/traits/is_standard_layout.hpp"
#include "vertex/core/traits/is_trivially_copyable.hpp"
#include "vertex/core/traits/is_unbounded_array.hpp"
#include "vertex/core/traits/is_unsigned.hpp"
#include "vertex/core/traits/is_volatile.hpp"

//=============================================================================
// Supported operations
//=============================================================================

// Construction

#include "vertex/core/traits/is_constructible.hpp"
#include "vertex/core/traits/is_nothrow_constructible.hpp"
#include "vertex/core/traits/is_trivially_constructible.hpp"

#include "vertex/core/traits/is_default_constructible.hpp"
#include "vertex/core/traits/is_nothrow_default_constructible.hpp"
#include "vertex/core/traits/is_trivially_default_constructible.hpp"

#include "vertex/core/traits/is_copy_constructible.hpp"
#include "vertex/core/traits/is_nothrow_copy_constructible.hpp"
#include "vertex/core/traits/is_trivially_copy_constructible.hpp"

#include "vertex/core/traits/is_move_constructible.hpp"
#include "vertex/core/traits/is_nothrow_move_constructible.hpp"
#include "vertex/core/traits/is_trivially_move_constructible.hpp"

// Assignment

#include "vertex/core/traits/is_assignable.hpp"
#include "vertex/core/traits/is_nothrow_assignable.hpp"
#include "vertex/core/traits/is_trivially_assignable.hpp"

#include "vertex/core/traits/is_copy_assignable.hpp"
#include "vertex/core/traits/is_nothrow_copy_assignable.hpp"
#include "vertex/core/traits/is_trivially_copy_assignable.hpp"

#include "vertex/core/traits/is_move_assignable.hpp"
#include "vertex/core/traits/is_nothrow_move_assignable.hpp"
#include "vertex/core/traits/is_trivially_move_assignable.hpp"

// Destruction

#include "vertex/core/traits/is_destructible.hpp"
#include "vertex/core/traits/is_nothrow_destructible.hpp"
#include "vertex/core/traits/is_trivially_destructible.hpp"

#include "vertex/core/traits/has_virtual_destructor.hpp"

// Swapping

#include "vertex/core/traits/is_nothrow_swappable.hpp"
#include "vertex/core/traits/is_nothrow_swappable_with.hpp"
#include "vertex/core/traits/is_swappable.hpp"
#include "vertex/core/traits/is_swappable_with.hpp"

//=============================================================================
// Type relationships
//=============================================================================

#include "vertex/core/traits/is_base_of.hpp"
#include "vertex/core/traits/is_convertible.hpp"
#include "vertex/core/traits/is_invocable.hpp"
#include "vertex/core/traits/is_nothrow_convertible.hpp"
#include "vertex/core/traits/is_nothrow_invocable.hpp"
#include "vertex/core/traits/is_same.hpp"

//=============================================================================
// Evaluation context
//=============================================================================

#include "vertex/core/traits/is_constant_evaluated.hpp"

//=============================================================================
// Property queries
//=============================================================================

#include "vertex/core/traits/alignment_of.hpp"
#include "vertex/core/traits/extent.hpp"
#include "vertex/core/traits/rank.hpp"

//=============================================================================
// Transformations: const / volatile
//=============================================================================

#include "vertex/core/traits/add_const.hpp"
#include "vertex/core/traits/add_cv.hpp"
#include "vertex/core/traits/add_volatile.hpp"
#include "vertex/core/traits/copy_cv.hpp"
#include "vertex/core/traits/remove_const.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_volatile.hpp"

//=============================================================================
// Transformations: references
//=============================================================================

#include "vertex/core/traits/add_lvalue_reference.hpp"
#include "vertex/core/traits/add_reference.hpp"
#include "vertex/core/traits/add_rvalue_reference.hpp"
#include "vertex/core/traits/copy_cv_ref.hpp"
#include "vertex/core/traits/copy_reference.hpp"
#include "vertex/core/traits/remove_cv_ref.hpp"
#include "vertex/core/traits/remove_reference.hpp"

//=============================================================================
// Transformations: pointers and arrays
//=============================================================================

#include "vertex/core/traits/add_pointer.hpp"
#include "vertex/core/traits/remove_all_extents.hpp"
#include "vertex/core/traits/remove_extent.hpp"
#include "vertex/core/traits/remove_pointer.hpp"

//=============================================================================
// Transformations: sign and size
//=============================================================================

#include "vertex/core/traits/integer_by_size.hpp"
#include "vertex/core/traits/make_signed.hpp"
#include "vertex/core/traits/make_unsigned.hpp"

//=============================================================================
// Transformations: other
//=============================================================================

#include "vertex/core/traits/common_type.hpp"
#include "vertex/core/traits/decay.hpp"
#include "vertex/core/traits/invoke_result.hpp"
#include "vertex/core/traits/underlying_type.hpp"
#include "vertex/core/traits/unwrap_enum.hpp"

//=============================================================================
// Container
//=============================================================================

#include "vertex/core/traits/value_type.hpp"

//=============================================================================
// Macros
//=============================================================================

#include "vertex/core/traits/requires.hpp"
#include "vertex/core/traits/strip.hpp"
