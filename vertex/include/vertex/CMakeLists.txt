#--------------------------------------------------------------------
# vertex
#--------------------------------------------------------------------

# In dependency order: each one only depends on those above it. The test_layers target
# checks this.
#
#   config  macros only
#   base    single values and raw bytes: traits, bit, math, memory, errors, hash, time
#   cpu     atomics, barriers and other instructions
#   os      raw system calls and heap memory, as plain structs and free functions
#   std     iterators, algorithms, containers, strings, and types that own resources
#
# Something that could go in more than one belongs in the first that has all it needs.
add_subdirectory(config)
add_subdirectory(base)
add_subdirectory(cpu)
add_subdirectory(os)
add_subdirectory(std)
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
