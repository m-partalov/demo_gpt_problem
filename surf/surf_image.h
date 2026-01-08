#pragma once

#include "surf_defs.h"

NAMESPACE_SURF

class surf_image : public surf_object {
public:
    surf_image( surf_graphics_server* server, surf_gl_image_ptr ptr );
    ~surf_image() override;

    void draw( surf_context_ptr ctx,
              surf_point const &top_left,
              surf_point const &bottom_left,
              surf_point const &top_right,
              surf_point const &bottom_right,
              surf_rect const &rect_from,
              surf_draw_image_flags tile ) ;
    void draw( surf_context_ptr ctx, surf_rect const &rect,
               surf_draw_image_flags tile = tile_flag_none ) ;
    void draw( surf_context_ptr ctx, surf_point const &point, bool check_blend = true,
               surf_draw_image_flags tile = tile_flag_none ) ;
    void draw( surf_context_ptr ctx, surf_rect const &rect_to,
              surf_rect const &rect_from,
              surf_draw_image_flags tile = tile_flag_none ) ;
    void draw( surf_context_ptr ctx, const surf_rect& rect_to,
              const surf_rect& rect_from,
              const surf_image_corners_color& colors, surf_draw_image_flags tile = tile_flag_none) ;
    void draw( surf_context_ptr ctx, const surf_image_corners& dst,
              const surf_image_corners& src, surf_draw_image_flags tile = tile_flag_none) ;


    void draw_triangles( surf_context_ptr ctx, const surf_image_points& points, bool blend = true ) ;

    void draw_with_mask( surf_context_ptr ctx,
                        surf_rect const &rect,
                        surf_point const &src_offset,
                        const surf_image_ptr& mask,
                        surf_draw_image_flags tile = tile_flag_none) ;

    surf_color get_color( const surf_npoint& point ) ;
    //void to_vector( std::vector<surf_color> &result, const surf_nsize &to_size, const surf_nrect &from_rect );

    surf_dword  get_memory_usage() const ;
    surf_nsize  get_size() const ;
    bool    is_downsampled() const ;

    bool have_alpha() const ;
    bool premultiplied_alpha() const ;

    void set_filtering( bool enabled , bool mipmaps = false ) ;

    //dangerous functions
    void set_subimage_data(surf_byte const* data, int x, int y, int w, int h) ;
    surf_nsize get_raw_size() const ;
    int get_format() const ;

    const surf_string& get_name() ;

    void* lock_image_memory() ;
    void unlock_image_memory() ;

    surf_compressed_texture_format compression() const;
    void override_have_alpha(bool have_alpha) ;

    const surf_gl_image_ptr& get_impl() const { return impl; }
    /// for software rendering
#if !defined(SURF_ALLOW_LOWLEVEL_IMAGE_ACCESS)
protected:
#endif
    bool set_image_data( surf_image_info const &image_info, surf_create_image_info const &create_info );
    bool reset_image_data(surf_image_info const &image_info);

    void clear();

private:
    surf_graphics_server* server;
    surf_gl_image_ptr   impl;
    friend class surf_curve;
    friend class surf_mesh;
    friend class surf_billboard;
    friend class surf_context;
    friend class surf_rendertarget;
};

END_NAMESPACE_SURF
