#--------------------------------------------------------------------
# vertex/pixel
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    raw_pixel.hpp
    raw_transform.hpp

    surface.hpp
    pixel_format.hpp
    iterator.hpp
    sampler.hpp

    raw_palette_block.hpp
    palette.hpp
    palette_surface.hpp
    palette_surface_iterator.hpp

    filter/filter_box.hpp
    filter/filter_nearest.hpp
    filter/filter_bilinear.hpp
    filter/filter_bicubic.hpp

    blit.hpp
    draw.hpp

    mipmaps.hpp
    mask.hpp

    surface_transform.hpp
    surface_manip.hpp
)
