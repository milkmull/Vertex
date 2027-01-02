#--------------------------------------------------------------------
# Layer check
#
# Run with: cmake -DVX_ROOT=<repo>/vertex -P check_layers.cmake
#--------------------------------------------------------------------

cmake_minimum_required(VERSION 3.15)

# What each layer may include, besides itself.
set(LAYERS config base cpu os std)
set(ALLOWED_config "")
set(ALLOWED_base config)
set(ALLOWED_cpu config base)
set(ALLOWED_os config base cpu)
set(ALLOWED_std config base cpu os)

# The only exceptions, as "file -> include"
set(EXCEPTIONS
    # the lock pool needs a native lock
    "src/vertex_impl/cpu/atomic/lock_pool.cpp -> vertex_impl/os/windows/windows.hpp"
)

# Files that are not part of the build and still use old paths. Remove them from this
# list as they are ported or deleted.
set(IGNORED
    "src/vertex_impl/os/dummy/.*"
)

set(ERRORS "")

function(check_file FILE LAYER RULES)

    file(STRINGS "${VX_ROOT}/${FILE}" LINES REGEX "^[ \t]*#[ \t]*include[ \t]*[\"<]vertex(_impl)?/")

    foreach(LINE IN LISTS LINES)

        string(REGEX REPLACE "^[^\"<]*[\"<]([^\">]+)[\">].*$" "\\1" INCLUDED "${LINE}")
        string(REGEX REPLACE "^vertex(_impl)?/([^/]+)/.*$" "\\2" INCLUDED_LAYER "${INCLUDED}")

        if(INCLUDED_LAYER STREQUAL LAYER OR INCLUDED_LAYER IN_LIST RULES OR "${FILE} -> ${INCLUDED}" IN_LIST EXCEPTIONS)
            continue()
        endif()

        list(APPEND ERRORS "${FILE} -> ${INCLUDED}")

    endforeach()

    set(ERRORS "${ERRORS}" PARENT_SCOPE)

endfunction()

foreach(LAYER IN LISTS LAYERS)

    file(GLOB_RECURSE FILES RELATIVE "${VX_ROOT}"
        "${VX_ROOT}/include/vertex/${LAYER}/*.hpp"
        "${VX_ROOT}/src/vertex_impl/${LAYER}/*.hpp"
        "${VX_ROOT}/src/vertex_impl/${LAYER}/*.cpp"
    )

    # Catches a wrong VX_ROOT or a renamed layer
    if(NOT FILES)
        message(FATAL_ERROR "No files found for layer '${LAYER}' in '${VX_ROOT}'")
    endif()

    foreach(PATTERN IN LISTS IGNORED)
        list(FILTER FILES EXCLUDE REGEX "^${PATTERN}$")
    endforeach()

    foreach(FILE IN LISTS FILES)
        check_file("${FILE}" "${LAYER}" "${ALLOWED_${LAYER}}")
    endforeach()

endforeach()

# The tests of base must not need anything above it either
file(GLOB_RECURSE FILES RELATIVE "${VX_ROOT}" "${VX_ROOT}/../test/src/vertex_test/base/*.[ch]pp")
foreach(FILE IN LISTS FILES)
    check_file("${FILE}" base "${ALLOWED_base}")
endforeach()

if(ERRORS)
    list(JOIN ERRORS "\n  " ERRORS)
    message(FATAL_ERROR "These includes break the layer order:\n  ${ERRORS}\n")
endif()
