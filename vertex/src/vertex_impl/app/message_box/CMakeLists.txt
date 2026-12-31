#--------------------------------------------------------------------
# vertex_impl/app/message_box
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _platform/platform_message_box.hpp
    message_box_internal.hpp
    message_box.cpp
)

#--------------------------------------------------------------------
# Platform
#--------------------------------------------------------------------

if(VX_CMAKE_OS_WINDOWS)

    target_sources(Vertex PRIVATE
        _platform/windows/windows_message_box.hpp
        _platform/windows/windows_message_box.cpp
    )

endif()
