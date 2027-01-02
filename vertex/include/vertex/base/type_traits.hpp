#pragma once

//=============================================================================
// Foundation and metaprogramming helpers
//=============================================================================

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/conditional.hpp"
#include "vertex/base/traits/conjunction.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/disjunction.hpp"
#include "vertex/base/traits/enable_if.hpp"
#include "vertex/base/traits/first.hpp"
#include "vertex/base/traits/index_sequence.hpp"
#include "vertex/base/traits/integral_constant.hpp"
#include "vertex/base/traits/is_detected.hpp"
#include "vertex/base/traits/is_one_of.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/base/traits/negation.hpp"
#include "vertex/base/traits/nonesuch.hpp"
#include "vertex/base/traits/result_types.hpp"
#include "vertex/base/traits/type_identity.hpp"

//=============================================================================
// Primary type categories
//=============================================================================

#include "vertex/base/traits/is_array.hpp"
#include "vertex/base/traits/is_class.hpp"
#include "vertex/base/traits/is_enum.hpp"
#include "vertex/base/traits/is_floating_point.hpp"
#include "vertex/base/traits/is_function.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_lvalue_reference.hpp"
#include "vertex/base/traits/is_member_function_pointer.hpp"
#include "vertex/base/traits/is_member_object_pointer.hpp"
#include "vertex/base/traits/is_null_pointer.hpp"
#include "vertex/base/traits/is_pointer.hpp"
#include "vertex/base/traits/is_rvalue_reference.hpp"
#include "vertex/base/traits/is_union.hpp"
#include "vertex/base/traits/is_void.hpp"

// Additional categories

#include "vertex/base/traits/is_boolean.hpp"
#include "vertex/base/traits/is_character.hpp"

//=============================================================================
// Composite type categories
//=============================================================================

#include "vertex/base/traits/is_arithmetic.hpp"
#include "vertex/base/traits/is_compound.hpp"
#include "vertex/base/traits/is_fundamental.hpp"
#include "vertex/base/traits/is_member_pointer.hpp"
#include "vertex/base/traits/is_object.hpp"
#include "vertex/base/traits/is_reference.hpp"
#include "vertex/base/traits/is_scalar.hpp"

//=============================================================================
// Type properties
//=============================================================================

#include "vertex/base/traits/is_abstract.hpp"
#include "vertex/base/traits/is_bounded_array.hpp"
#include "vertex/base/traits/is_complete.hpp"
#include "vertex/base/traits/is_complete_or_exempt.hpp"
#include "vertex/base/traits/is_const.hpp"
#include "vertex/base/traits/is_aggregate.hpp"
#include "vertex/base/traits/is_empty.hpp"
#include "vertex/base/traits/is_final.hpp"
#include "vertex/base/traits/is_pod.hpp"
#include "vertex/base/traits/is_polymorphic.hpp"
#include "vertex/base/traits/is_signed.hpp"
#include "vertex/base/traits/is_standard_layout.hpp"
#include "vertex/base/traits/is_trivially_copyable.hpp"
#include "vertex/base/traits/is_unbounded_array.hpp"
#include "vertex/base/traits/is_unsigned.hpp"
#include "vertex/base/traits/is_volatile.hpp"

//=============================================================================
// Supported operations
//=============================================================================

// Construction

#include "vertex/base/traits/is_constructible.hpp"
#include "vertex/base/traits/is_nothrow_constructible.hpp"
#include "vertex/base/traits/is_trivially_constructible.hpp"

#include "vertex/base/traits/is_default_constructible.hpp"
#include "vertex/base/traits/is_nothrow_default_constructible.hpp"
#include "vertex/base/traits/is_trivially_default_constructible.hpp"

#include "vertex/base/traits/is_copy_constructible.hpp"
#include "vertex/base/traits/is_nothrow_copy_constructible.hpp"
#include "vertex/base/traits/is_trivially_copy_constructible.hpp"

#include "vertex/base/traits/is_move_constructible.hpp"
#include "vertex/base/traits/is_nothrow_move_constructible.hpp"
#include "vertex/base/traits/is_trivially_move_constructible.hpp"

// Assignment

#include "vertex/base/traits/is_assignable.hpp"
#include "vertex/base/traits/is_nothrow_assignable.hpp"
#include "vertex/base/traits/is_trivially_assignable.hpp"

#include "vertex/base/traits/is_copy_assignable.hpp"
#include "vertex/base/traits/is_nothrow_copy_assignable.hpp"
#include "vertex/base/traits/is_trivially_copy_assignable.hpp"

#include "vertex/base/traits/is_move_assignable.hpp"
#include "vertex/base/traits/is_nothrow_move_assignable.hpp"
#include "vertex/base/traits/is_trivially_move_assignable.hpp"

// Destruction

#include "vertex/base/traits/is_destructible.hpp"
#include "vertex/base/traits/is_nothrow_destructible.hpp"
#include "vertex/base/traits/is_trivially_destructible.hpp"

#include "vertex/base/traits/has_virtual_destructor.hpp"

// Swapping

#include "vertex/base/traits/is_nothrow_swappable.hpp"
#include "vertex/base/traits/is_nothrow_swappable_with.hpp"
#include "vertex/base/traits/is_swappable.hpp"
#include "vertex/base/traits/is_swappable_with.hpp"

//=============================================================================
// Type relationships
//=============================================================================

#include "vertex/base/traits/is_base_of.hpp"
#include "vertex/base/traits/is_convertible.hpp"
#include "vertex/base/traits/is_invocable.hpp"
#include "vertex/base/traits/is_nothrow_convertible.hpp"
#include "vertex/base/traits/is_nothrow_invocable.hpp"
#include "vertex/base/traits/is_same.hpp"

//=============================================================================
// Evaluation context
//=============================================================================

#include "vertex/base/traits/is_constant_evaluated.hpp"

//=============================================================================
// Property queries
//=============================================================================

#include "vertex/base/traits/alignment_of.hpp"
#include "vertex/base/traits/extent.hpp"
#include "vertex/base/traits/rank.hpp"

//=============================================================================
// Transformations: const / volatile
//=============================================================================

#include "vertex/base/traits/add_const.hpp"
#include "vertex/base/traits/add_cv.hpp"
#include "vertex/base/traits/add_volatile.hpp"
#include "vertex/base/traits/copy_cv.hpp"
#include "vertex/base/traits/remove_const.hpp"
#include "vertex/base/traits/remove_cv.hpp"
#include "vertex/base/traits/remove_volatile.hpp"

//=============================================================================
// Transformations: references
//=============================================================================

#include "vertex/base/traits/add_lvalue_reference.hpp"
#include "vertex/base/traits/add_reference.hpp"
#include "vertex/base/traits/add_rvalue_reference.hpp"
#include "vertex/base/traits/copy_cv_ref.hpp"
#include "vertex/base/traits/copy_reference.hpp"
#include "vertex/base/traits/remove_cv_ref.hpp"
#include "vertex/base/traits/remove_reference.hpp"

//=============================================================================
// Transformations: pointers and arrays
//=============================================================================

#include "vertex/base/traits/add_pointer.hpp"
#include "vertex/base/traits/remove_all_extents.hpp"
#include "vertex/base/traits/remove_extent.hpp"
#include "vertex/base/traits/remove_pointer.hpp"

//=============================================================================
// Transformations: sign and size
//=============================================================================

#include "vertex/base/traits/integer_by_size.hpp"
#include "vertex/base/traits/make_signed.hpp"
#include "vertex/base/traits/make_unsigned.hpp"

//=============================================================================
// Transformations: other
//=============================================================================

#include "vertex/base/traits/common_type.hpp"
#include "vertex/base/traits/decay.hpp"
#include "vertex/base/traits/invoke_result.hpp"
#include "vertex/base/traits/underlying_type.hpp"
#include "vertex/base/traits/unwrap_enum.hpp"

//=============================================================================
// Container
//=============================================================================

#include "vertex/base/traits/value_type.hpp"

//=============================================================================
// Macros
//=============================================================================

#include "vertex/base/traits/requires.hpp"
#include "vertex/base/traits/strip.hpp"
