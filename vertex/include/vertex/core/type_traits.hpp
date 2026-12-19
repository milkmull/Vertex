#pragma once

//=============================================================================
// Foundation and metaprogramming helpers
//=============================================================================

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/conditional.hpp"
#include "vertex/core/_traits/conjunction.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/disjunction.hpp"
#include "vertex/core/_traits/enable_if.hpp"
#include "vertex/core/_traits/first.hpp"
#include "vertex/core/_traits/index_sequence.hpp"
#include "vertex/core/_traits/integral_constant.hpp"
#include "vertex/core/_traits/is_detected.hpp"
#include "vertex/core/_traits/is_one_of.hpp"
#include "vertex/core/_traits/make_void.hpp"
#include "vertex/core/_traits/negation.hpp"
#include "vertex/core/_traits/nonesuch.hpp"
#include "vertex/core/_traits/result_types.hpp"
#include "vertex/core/_traits/type_identity.hpp"

//=============================================================================
// Primary type categories
//=============================================================================

#include "vertex/core/_traits/is_array.hpp"
#include "vertex/core/_traits/is_class.hpp"
#include "vertex/core/_traits/is_enum.hpp"
#include "vertex/core/_traits/is_floating_point.hpp"
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/_traits/is_integral.hpp"
#include "vertex/core/_traits/is_lvalue_reference.hpp"
#include "vertex/core/_traits/is_member_function_pointer.hpp"
#include "vertex/core/_traits/is_member_object_pointer.hpp"
#include "vertex/core/_traits/is_null_pointer.hpp"
#include "vertex/core/_traits/is_pointer.hpp"
#include "vertex/core/_traits/is_rvalue_reference.hpp"
#include "vertex/core/_traits/is_union.hpp"
#include "vertex/core/_traits/is_void.hpp"

// Additional categories

#include "vertex/core/_traits/is_boolean.hpp"
#include "vertex/core/_traits/is_character.hpp"

//=============================================================================
// Composite type categories
//=============================================================================

#include "vertex/core/_traits/is_arithmetic.hpp"
#include "vertex/core/_traits/is_compound.hpp"
#include "vertex/core/_traits/is_fundamental.hpp"
#include "vertex/core/_traits/is_member_pointer.hpp"
#include "vertex/core/_traits/is_object.hpp"
#include "vertex/core/_traits/is_reference.hpp"
#include "vertex/core/_traits/is_scalar.hpp"

//=============================================================================
// Type properties
//=============================================================================

#include "vertex/core/_traits/is_abstract.hpp"
#include "vertex/core/_traits/is_bounded_array.hpp"
#include "vertex/core/_traits/is_complete.hpp"
#include "vertex/core/_traits/is_complete_or_exempt.hpp"
#include "vertex/core/_traits/is_const.hpp"
#include "vertex/core/_traits/is_empty.hpp"
#include "vertex/core/_traits/is_final.hpp"
#include "vertex/core/_traits/is_pod.hpp"
#include "vertex/core/_traits/is_polymorphic.hpp"
#include "vertex/core/_traits/is_signed.hpp"
#include "vertex/core/_traits/is_standard_layout.hpp"
#include "vertex/core/_traits/is_trivially_copyable.hpp"
#include "vertex/core/_traits/is_unbounded_array.hpp"
#include "vertex/core/_traits/is_unsigned.hpp"
#include "vertex/core/_traits/is_volatile.hpp"

//=============================================================================
// Supported operations
//=============================================================================

// Construction

#include "vertex/core/_traits/is_constructible.hpp"
#include "vertex/core/_traits/is_nothrow_constructible.hpp"
#include "vertex/core/_traits/is_trivially_constructible.hpp"

#include "vertex/core/_traits/is_default_constructible.hpp"
#include "vertex/core/_traits/is_nothrow_default_constructible.hpp"
#include "vertex/core/_traits/is_trivially_default_constructible.hpp"

#include "vertex/core/_traits/is_copy_constructible.hpp"
#include "vertex/core/_traits/is_nothrow_copy_constructible.hpp"
#include "vertex/core/_traits/is_trivially_copy_constructible.hpp"

#include "vertex/core/_traits/is_move_constructible.hpp"
#include "vertex/core/_traits/is_nothrow_move_constructible.hpp"
#include "vertex/core/_traits/is_trivially_move_constructible.hpp"

// Assignment

#include "vertex/core/_traits/is_assignable.hpp"
#include "vertex/core/_traits/is_nothrow_assignable.hpp"
#include "vertex/core/_traits/is_trivially_assignable.hpp"

#include "vertex/core/_traits/is_copy_assignable.hpp"
#include "vertex/core/_traits/is_nothrow_copy_assignable.hpp"
#include "vertex/core/_traits/is_trivially_copy_assignable.hpp"

#include "vertex/core/_traits/is_move_assignable.hpp"
#include "vertex/core/_traits/is_nothrow_move_assignable.hpp"
#include "vertex/core/_traits/is_trivially_move_assignable.hpp"

// Destruction

#include "vertex/core/_traits/is_destructible.hpp"
#include "vertex/core/_traits/is_nothrow_destructible.hpp"
#include "vertex/core/_traits/is_trivially_destructible.hpp"

#include "vertex/core/_traits/has_virtual_destructor.hpp"

// Swapping

#include "vertex/core/_traits/is_nothrow_swappable.hpp"
#include "vertex/core/_traits/is_nothrow_swappable_with.hpp"
#include "vertex/core/_traits/is_swappable.hpp"
#include "vertex/core/_traits/is_swappable_with.hpp"

//=============================================================================
// Type relationships
//=============================================================================

#include "vertex/core/_traits/is_base_of.hpp"
#include "vertex/core/_traits/is_convertible.hpp"
#include "vertex/core/_traits/is_invocable.hpp"
#include "vertex/core/_traits/is_nothrow_convertible.hpp"
#include "vertex/core/_traits/is_nothrow_invocable.hpp"
#include "vertex/core/_traits/is_same.hpp"

//=============================================================================
// Property queries
//=============================================================================

#include "vertex/core/_traits/alignment_of.hpp"
#include "vertex/core/_traits/extent.hpp"
#include "vertex/core/_traits/rank.hpp"

//=============================================================================
// Transformations: const / volatile
//=============================================================================

#include "vertex/core/_traits/add_const.hpp"
#include "vertex/core/_traits/add_cv.hpp"
#include "vertex/core/_traits/add_volatile.hpp"
#include "vertex/core/_traits/copy_cv.hpp"
#include "vertex/core/_traits/remove_const.hpp"
#include "vertex/core/_traits/remove_cv.hpp"
#include "vertex/core/_traits/remove_volatile.hpp"

//=============================================================================
// Transformations: references
//=============================================================================

#include "vertex/core/_traits/add_lvalue_reference.hpp"
#include "vertex/core/_traits/add_reference.hpp"
#include "vertex/core/_traits/add_rvalue_reference.hpp"
#include "vertex/core/_traits/copy_cv_ref.hpp"
#include "vertex/core/_traits/copy_reference.hpp"
#include "vertex/core/_traits/remove_cv_ref.hpp"
#include "vertex/core/_traits/remove_reference.hpp"

//=============================================================================
// Transformations: pointers and arrays
//=============================================================================

#include "vertex/core/_traits/add_pointer.hpp"
#include "vertex/core/_traits/remove_all_extents.hpp"
#include "vertex/core/_traits/remove_extent.hpp"
#include "vertex/core/_traits/remove_pointer.hpp"

//=============================================================================
// Transformations: sign and size
//=============================================================================

#include "vertex/core/_traits/integer_by_size.hpp"
#include "vertex/core/_traits/make_signed.hpp"
#include "vertex/core/_traits/make_unsigned.hpp"

//=============================================================================
// Transformations: other
//=============================================================================

#include "vertex/core/_traits/common_type.hpp"
#include "vertex/core/_traits/decay.hpp"
#include "vertex/core/_traits/invoke_result.hpp"
#include "vertex/core/_traits/underlying_type.hpp"

//=============================================================================
// Container
//=============================================================================

#include "vertex/core/_traits/value_type.hpp"

//=============================================================================
// Macros
//=============================================================================

#include "vertex/core/_traits/requires.hpp"
#include "vertex/core/_traits/strip.hpp"
