#--------------------------------------------------------------------
# Uninstall
#
# Adds an "uninstall" target that removes the installed files.
#--------------------------------------------------------------------

# Skipped if a parent project already has an "uninstall" target
if(NOT TARGET uninstall)

    configure_file(
        "${CMAKE_CURRENT_LIST_DIR}/Uninstall.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/Uninstall.cmake"
        @ONLY
    )

    add_custom_target(uninstall
        COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_BINARY_DIR}/cmake/Uninstall.cmake"
    )

endif()
