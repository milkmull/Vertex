#--------------------------------------------------------------------
# vertex_test/os_old
#--------------------------------------------------------------------

# Not part of the build. These tests were written for the old class based API, and are kept
# to port to std once it has wrappers for these parts of os.

#vx_add_test(test_os_io "os" io.cpp)
#vx_add_test(test_os_system_info "os" system_info.cpp)
#vx_add_test(test_os_locale "os" locale.cpp)

#vx_add_test(test_os_path "os"
#    path.hpp
#    path.cpp
#)

#vx_add_test(test_os_file "os" file.cpp)
#vx_add_test(test_os_filesystem "os" filesystem.cpp)
#vx_add_test(test_os_time "os" time.cpp)

#vx_add_test(os_child_process "os" child_process.cpp)
#vx_add_test(test_os_process "os" process.cpp)
#add_dependencies(test_os_process os_child_process)
#vx_add_test(test_os_thread "os" thread.cpp)
#vx_add_test(test_os_mutex "os" mutex.cpp)

#vx_add_test(test_os_random "os" random.cpp)

# Shared library

#vx_add_test(test_os_shared_library "os" shared_library.cpp)
#add_dependencies(test_os_shared_library os_shared_library)
