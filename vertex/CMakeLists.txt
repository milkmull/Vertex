#--------------------------------------------------------------------
# Library
#--------------------------------------------------------------------

# Header only target
add_library(Vertex_Headers INTERFACE)
add_library(Vertex::Headers ALIAS Vertex_Headers)
set_target_properties(Vertex_Headers PROPERTIES EXPORT_NAME "Headers")

# Shared or static library
if(VX_BUILD_SHARED_LIBS)
    add_library(Vertex SHARED)
    add_library(Vertex::Vertex_Shared ALIAS Vertex)
    set_target_properties(Vertex PROPERTIES EXPORT_NAME "Vertex_Shared")
else()
    add_library(Vertex STATIC)
    add_library(Vertex::Vertex_Static ALIAS Vertex)
    set_target_properties(Vertex PROPERTIES EXPORT_NAME "Vertex_Static")
endif()

#--------------------------------------------------------------------
# Properties
#--------------------------------------------------------------------

target_compile_features(Vertex_Headers INTERFACE cxx_std_${CMAKE_CXX_STANDARD})
target_compile_features(Vertex PUBLIC cxx_std_${CMAKE_CXX_STANDARD})

vx_enable_warnings(Vertex)
vx_disable_math_errno(Vertex)
vx_enable_asan(Vertex)
vx_check_features(Vertex)

set_target_properties(Vertex PROPERTIES
    LINKER_LANGUAGE CXX

    ARCHIVE_OUTPUT_DIRECTORY     "${PROJECT_BINARY_DIR}/lib"
    LIBRARY_OUTPUT_DIRECTORY     "${PROJECT_BINARY_DIR}/lib"
    RUNTIME_OUTPUT_DIRECTORY     "${PROJECT_BINARY_DIR}/bin"
    PDB_OUTPUT_DIRECTORY         "${PROJECT_BINARY_DIR}/lib"
    COMPILE_PDB_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
)

if(VX_BUILD_SHARED_LIBS)

    vx_hide_symbols(Vertex)

    set_target_properties(Vertex PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        DEFINE_SYMBOL "VX_BUILDING_SHARED"
        DEBUG_POSTFIX "_d"
    )

else()

    target_compile_definitions(Vertex PUBLIC VX_STATIC)

    # The suffix lets static and shared builds share a folder
    set_target_properties(Vertex PROPERTIES
        DEBUG_POSTFIX          "_static_d"
        RELEASE_POSTFIX        "_static"
        MINSIZEREL_POSTFIX     "_static"
        RELWITHDEBINFO_POSTFIX "_static"
    )

endif()

target_compile_definitions(Vertex PRIVATE $<$<CONFIG:Debug>:VX_CMAKE_DEBUG>)

# Public, because std/time/time.hpp uses it
if(VX_TICKS_FROM_ZERO)
    target_compile_definitions(Vertex PUBLIC VX_TICKS_FROM_ZERO)
endif()

if(VX_DUMMY_PLATFORM)
    target_compile_definitions(Vertex PRIVATE VX_DUMMY_PLATFORM)
endif()

#--------------------------------------------------------------------
# Files
#--------------------------------------------------------------------

target_include_directories(Vertex_Headers INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:include>"
)

target_include_directories(Vertex
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:include>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

set(VX_THIRD_PARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party")

add_subdirectory(include/vertex)
add_subdirectory(src/vertex_impl)

# Debugger visualizers for the containers (embedded in the PDB of every consumer)
if(MSVC)

    set(VX_NATVIS_FILE "${CMAKE_CURRENT_SOURCE_DIR}/natvis/vertex.natvis")

    target_sources(Vertex PRIVATE "${VX_NATVIS_FILE}")
    target_link_options(Vertex INTERFACE "$<BUILD_INTERFACE:/NATVIS:${VX_NATVIS_FILE}>")
    target_link_options(Vertex_Headers INTERFACE "$<BUILD_INTERFACE:/NATVIS:${VX_NATVIS_FILE}>")

endif()

vx_create_source_groups(Vertex "${CMAKE_CURRENT_SOURCE_DIR}")

#--------------------------------------------------------------------
# Windows version resource
#--------------------------------------------------------------------

# Generated in two steps: configure_file fills in the @VARIABLES@, then
# file(GENERATE) fills in the per configuration DLL name, which includes the
# debug postfix.
if(VX_BUILD_SHARED_LIBS AND VX_CMAKE_OS_WINDOWS)

    enable_language(RC)

    set(VX_RC_FILE "${CMAKE_CURRENT_BINARY_DIR}/vertex_$<CONFIG>.rc")

    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/src/vertex_impl/os/windows/version.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/version.rc.gen"
        @ONLY
    )

    file(GENERATE
        OUTPUT "${VX_RC_FILE}"
        INPUT  "${CMAKE_CURRENT_BINARY_DIR}/version.rc.gen"
    )

    set_source_files_properties("${VX_RC_FILE}" PROPERTIES GENERATED ON)
    target_sources(Vertex PRIVATE "${VX_RC_FILE}")

endif()

include("${PROJECT_SOURCE_DIR}/cmake/Install.cmake")
