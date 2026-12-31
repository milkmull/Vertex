#--------------------------------------------------------------------
# vertex/app
#--------------------------------------------------------------------

if(VX_APP_VIDEO_ENABLED)
    target_compile_definitions(Vertex PUBLIC VX_APP_VIDEO_ENABLED)
endif()

target_sources(Vertex PRIVATE
    app.hpp
    message_box.hpp

    id.hpp

    _priv/main_impl.hpp
    main.hpp
)

#--------------------------------------------------------------------
# Modules
#--------------------------------------------------------------------

add_subdirectory(hints)
add_subdirectory(event)

if(VX_APP_VIDEO_ENABLED)
    add_subdirectory(input)
    add_subdirectory(video)
endif()
