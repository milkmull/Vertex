#--------------------------------------------------------------------
# vertex_impl/app
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    app_internal.hpp
    app.cpp
)

#--------------------------------------------------------------------
# Modules
#--------------------------------------------------------------------

add_subdirectory(main)
add_subdirectory(hints)
add_subdirectory(event)
add_subdirectory(message_box)

if(VX_APP_VIDEO_ENABLED)
    add_subdirectory(input)
    add_subdirectory(video)
endif()
