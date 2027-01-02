#--------------------------------------------------------------------
# vertex
#--------------------------------------------------------------------

# In dependency order: each one only depends on those above it, except that
# core/memory.hpp includes os/heap.hpp.
add_subdirectory(config)
add_subdirectory(base)
add_subdirectory(cpu)
add_subdirectory(core)
#add_subdirectory(os)
#add_subdirectory(std)
#add_subdirectory(system)
#add_subdirectory(util)
#add_subdirectory(math)
#add_subdirectory(pixel)

#if(VX_IMAGE_ENABLED)
#    add_subdirectory(image)
#endif()

#if(VX_APP_ENABLED)
#    add_subdirectory(app)
#endif()
