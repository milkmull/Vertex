#--------------------------------------------------------------------
# vertex_test/base
#--------------------------------------------------------------------

# Type support
vx_add_test(test_base_addressof "base" addressof.cpp)
vx_add_test(test_base_launder "base" launder.cpp)
vx_add_test(test_base_type_traits "base" type_traits.cpp)

# Utilities
vx_add_test(test_base_byte "base" byte.cpp)
vx_add_test(test_base_flags "base" flags.cpp)
vx_add_test(test_base_hex "base" hex.cpp)
vx_add_test(test_base_scoped_enum "base" scoped_enum.cpp)
vx_add_test(test_base_utility "base" utility.cpp)

# Memory & object lifetime
vx_add_test(test_base_aligned_storage "base" aligned_storage.cpp)
vx_add_test(test_base_memory "base" memory.cpp)
vx_add_test(test_base_object_lifetime "base" object_lifetime.cpp)
vx_add_test(test_base_variant_storage "base" variant_storage.cpp)

# Error handling
vx_add_test(test_base_error_code "base" error_code.cpp)
vx_add_test(test_base_expected "base" expected.cpp)

# Numerics
vx_add_test(test_base_bit "base" bit.cpp)
#vx_add_test(test_base_bit_exp "base" bit_exp.cpp)
vx_add_test(test_base_float "base" float.cpp)
vx_add_test(test_base_math "base" math.cpp)
vx_add_test(test_base_hash "base" hash.cpp)

# Time
vx_add_test(test_base_datetime "base" datetime.cpp)
vx_add_test(test_base_duration "base" duration.cpp)
vx_add_test(test_base_time_point "base" time_point.cpp)

# C strings & characters
vx_add_test(test_base_character "base/string" string/character.cpp)
vx_add_test(test_base_cstring "base/string" string/cstring.cpp)

# Profiles
#vx_add_test(test_base_profile_bit "base" profile_bit.cpp)
#vx_add_test(test_base_profile_datetime "base" profile_datetime.cpp)
#vx_add_test(test_base_profile_expected "base" profile_expected.cpp)
#vx_add_test(test_base_profile_memory "base" profile_memory.cpp)
