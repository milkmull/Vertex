#--------------------------------------------------------------------
# vertex_test/config
#--------------------------------------------------------------------

vx_add_test(test_config "config" config.cpp)

#--------------------------------------------------------------------
# Layer check
#--------------------------------------------------------------------

# Fails the build if a layer includes a header from a layer above it. The rules
# are at the top of check_layers.cmake.
add_custom_target(test_layers ALL
    COMMAND "${CMAKE_COMMAND}"
        "-DVX_ROOT=${PROJECT_SOURCE_DIR}/vertex"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check_layers.cmake"
    COMMENT "Checking layer dependencies"
    VERBATIM
)
set_target_properties(test_layers PROPERTIES FOLDER "Tests/config")

#--------------------------------------------------------------------
# Header checks
#--------------------------------------------------------------------

# Compiles every public header on its own, in each C++ standard the compiler
# supports. This catches missing includes and standard specific errors. Folders
# that start with an underscore are private and are skipped.
#
# Not part of the default build, because it compiles several hundred files. Run
# it with: cmake --build <dir> --target test_headers
#
# vx_add_header_check(<standard> <module>...)
function(vx_add_header_check STANDARD)

    set(TARGET "test_headers_cxx${STANDARD}")
    set(INCLUDE_DIR "${PROJECT_SOURCE_DIR}/vertex/include")
    set(SOURCES "")

    foreach(MODULE IN LISTS ARGN)

        file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS
            RELATIVE "${INCLUDE_DIR}"
            "${INCLUDE_DIR}/vertex/${MODULE}/*.hpp"
        )
        list(FILTER HEADERS EXCLUDE REGEX "/_")

        foreach(HEADER IN LISTS HEADERS)

            string(REGEX REPLACE "[/.]" "_" NAME "${HEADER}")
            set(SOURCE "${CMAKE_CURRENT_BINARY_DIR}/${TARGET}/${NAME}.cpp")

            # Included twice to check the include guard
            set(CONTENT "#include \"${HEADER}\"\n#include \"${HEADER}\"\n")
            file(GENERATE OUTPUT "${SOURCE}" CONTENT "${CONTENT}")
            list(APPEND SOURCES "${SOURCE}")

        endforeach()

    endforeach()

    add_library(${TARGET} OBJECT EXCLUDE_FROM_ALL ${SOURCES})
    target_link_libraries(${TARGET} PRIVATE Vertex)
    set_target_properties(${TARGET} PROPERTIES
        CXX_STANDARD ${STANDARD}
        FOLDER "Tests/config"
    )
    add_dependencies(test_headers ${TARGET})

endfunction()

add_custom_target(test_headers)
set_target_properties(test_headers PROPERTIES FOLDER "Tests/config")

foreach(STANDARD IN ITEMS 17 20 23)
    if("cxx_std_${STANDARD}" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
        vx_add_header_check(${STANDARD} config base cpu os std)
    endif()
endforeach()
