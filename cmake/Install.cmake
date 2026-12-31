#--------------------------------------------------------------------
# Install
#
# Install and export rules for the library. Included from
# vertex/CMakeLists.txt, so relative paths start there.
#--------------------------------------------------------------------

include(CMakePackageConfigHelpers)

# Headers
install(DIRECTORY "include/"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING PATTERN "*.hpp"
)

# Header only target
install(TARGETS Vertex_Headers
    EXPORT VertexHeaderTargets
    INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

# Library
install(TARGETS Vertex
    EXPORT VertexTargets
    ARCHIVE   DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY   DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME   DESTINATION "${CMAKE_INSTALL_BINDIR}"
    FRAMEWORK DESTINATION "."
)

# Debug symbols
if(MSVC)

    if(VX_BUILD_SHARED_LIBS)
        install(FILES "$<TARGET_PDB_FILE:Vertex>" DESTINATION "${CMAKE_INSTALL_BINDIR}" CONFIGURATIONS Debug OPTIONAL)
    else()
        # TARGET_PDB_FILE doesn't support static libraries, so find the files instead
        install(CODE "
            file(GLOB_RECURSE PDB_FILES \"${CMAKE_BINARY_DIR}/lib/Vertex*.pdb\")
            foreach(PDB \${PDB_FILES})
                file(INSTALL DESTINATION \"${CMAKE_INSTALL_PREFIX}/lib\" TYPE FILE FILES \${PDB})
            endforeach()
        " CONFIGURATIONS Debug)
    endif()

endif()

# Install the debugger visualizers
if(MSVC)

    install(FILES "natvis/vertex.natvis" DESTINATION "${CMAKE_INSTALL_DATADIR}/vertex")

    target_link_options(Vertex INTERFACE
        "$<INSTALL_INTERFACE:/NATVIS:${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/vertex/vertex.natvis>")

endif()

#--------------------------------------------------------------------
# Package configuration
#--------------------------------------------------------------------

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/VertexConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion
)

configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/VertexConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/VertexConfig.cmake"
    INSTALL_DESTINATION "cmake"
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/VertexConfigVersion.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/VertexConfig.cmake"
    DESTINATION "cmake"
)

#--------------------------------------------------------------------
# Exported targets
#--------------------------------------------------------------------

# A shared and a static build can be installed to the same prefix, so each
# has its own file.
if(VX_BUILD_SHARED_LIBS)
    set(VX_TARGETS_FILE "VertexSharedTargets.cmake")
else()
    set(VX_TARGETS_FILE "VertexStaticTargets.cmake")
endif()

install(EXPORT VertexHeaderTargets
    FILE "VertexHeaderTargets.cmake"
    NAMESPACE Vertex::
    DESTINATION "cmake"
)

install(EXPORT VertexTargets
    FILE "${VX_TARGETS_FILE}"
    NAMESPACE Vertex::
    DESTINATION "cmake"
)
