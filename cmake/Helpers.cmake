#--------------------------------------------------------------------
# Helpers
#--------------------------------------------------------------------

# Mirrors the folder structure below ROOT_DIR in IDEs
function(vx_create_source_groups TARGET ROOT_DIR)

    get_target_property(SOURCES ${TARGET} SOURCES)
    source_group(TREE "${ROOT_DIR}" FILES ${SOURCES})

endfunction()

# Copies the Vertex shared library next to an executable that needs it
function(vx_copy_shared_library TARGET)

    if(VX_BUILD_SHARED_LIBS)

        add_custom_command(TARGET ${TARGET} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:Vertex>"
                "$<TARGET_FILE_DIR:${TARGET}>"
            COMMENT "Copying the Vertex shared library for ${TARGET}."
        )

    endif()

endfunction()
