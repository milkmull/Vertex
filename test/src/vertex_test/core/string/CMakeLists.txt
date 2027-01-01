#--------------------------------------------------------------------
# vertex_test/core/string
#--------------------------------------------------------------------

#vx_add_test(test_core_string "core/string" string.cpp)
#vx_add_test(test_core_static_string "core/string" static_string.cpp)
#vx_add_test(test_core_cstring "core/string" cstring.cpp)
#vx_add_test(test_core_character "core/string" character.cpp)
#vx_add_test(test_core_char_ranges "core/string" char_ranges.cpp)
#vx_add_test(test_core_string_view "core/string" view.cpp)
vx_add_test(test_core_string_algorithms "core/string" algorithms.cpp)
vx_add_test(test_core_string_search "core/string" search.cpp)
vx_add_test(test_core_string_cast "core/string" cast.cpp)

# Profiles
vx_add_test(test_core_profile_search "core/string" profile_search.cpp)
vx_add_test(test_core_profile_transcode "core/string" profile_transcode.cpp)
