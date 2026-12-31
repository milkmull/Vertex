#--------------------------------------------------------------------
# vertex_test/util
#--------------------------------------------------------------------

vx_add_test(test_util_bit "util" bit/bit.cpp)
vx_add_test(test_util_endian "util" bit/endian.cpp)
vx_add_test(test_util_base64 "util" encode/base64.cpp)
vx_add_test(test_util_crypto "util" crypto/crypto.cpp)

vx_add_test(test_util_random "util"
    random/random.hpp
    random/random.cpp
)

vx_add_test(test_util_string "util" string/string.cpp)
vx_add_test(test_util_regex "util" string/regex.cpp)
vx_add_test(test_util_time "util" time/time.cpp)
