#--------------------------------------------------------------------
# vertex/config
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    macro.hpp
    feature_detection.hpp
    version_number.hpp

    compiler.hpp
    os.hpp
    platform.hpp
    architecture.hpp
    endian.hpp
    simd.hpp
    language.hpp
    build.hpp

    attributes.hpp
    cxx_features.hpp
    warnings.hpp
    sanitizers.hpp
    export.hpp
    source_location.hpp

    type_sizes.hpp

    version.hpp
)
