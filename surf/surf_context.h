#pragma once

#include "surf_defs.h"

NAMESPACE_SURF

class surf_context : public surf_object {
public:
    explicit surf_context( surf_graphics_server &s , const surf_nsize& screen_size);

    void    begin_frame(bool drawing);
    void    end_frame(bool drawing);

    void    store_state( surf_context_state &state ) const;
    void    restore_state( surf_context_state const &state );

    void    set_color( surf_color const &color ) ;
    const    surf_color& get_color() const { return m_color;}
    void    reset_color( surf_context_state const &state );

    void    set_width( surf_val v );
    void    set_smooth( bool v );

    void    set_clip_rect( surf_rect const &rect ) ;
    void    reset_clip() ;
    bool    is_clip_enabled() const;

    void    set_alpha_test( bool enabled, surf_val value ) ;
    bool    is_alpha_test_enabled() const;
    surf_val get_alpha_test_ref_value() const;

    void set_texture_unit(const surf_texture_ptr& texture, unsigned int slot) ;
    void set_brush( surf_image_ptr brush , surf_brush_mode mode = surf_brush_mode_mask_alpha) ;
    void set_brush( surf_image_ptr brush, surf_rect brush_region, surf_brush_mode mode = surf_brush_mode_mask_alpha) ;
    const surf_image_ptr& get_brush() const ;
    surf_brush_mode get_brush_mode() const ;
    surf_shader_program_ptr get_shader() const ;

    size_t brush_supported();

    void clear(const surf::surf_color& clr = surf::surf_color(0,0,0,1), bool depht=false, float depth_val=0 );
    void clear_depth(float depth_val = 0);
    void clear_stencil( unsigned int mask, int val );
    surf_graphics_server &server() ;

    /// transformations
    const surf_transform& get_transform() const  { return m_transform;}
    void set_transform( const surf_transform& tr ) ;

    /// dont use this functions everywere
    /// @todo make it private and use friends
    surf_point get_brush_offset() const;

    surf_rendertarget* current_target() const {
        return m_current_target;
    }
    
    void set_current_target(surf_rendertarget* target) {
        m_current_target = target;
    }

    void debug_draw_text( const surf_point& pos, const char* text ) ;
    
    void set_stencil_test_enabled( bool enabled );
    bool get_stencil_test_enabled();
    void set_stencil_func( surf_stencil_func func, int val, unsigned int mask );
    void set_stencil_mask( unsigned int mask );
    void set_stencil_op( surf_stencil_op fail, surf_stencil_op zfail, surf_stencil_op pass );

    ///
    /// Get Blend Type
    ///
    surf_blend_type get_blend_type() const ;

    ///
    /// Set Blend Type
    ///
    void set_blend_type(surf_blend_type value) ;
    
    void set_blend_enabled(bool enable) ;

    const surf_nsize& get_screen_size() const { return screen_size; }

    /// set 3d camera, null for reset to 2d rendering
    void set_viewport( const surf_viewport* view_port ) ;
    const surf_viewport* get_viewport() const ;
    void set_view_matrix( const surf::surf_matrix4x4& m ) ;
    void set_proj_matrix( const surf::surf_matrix4x4& m ) ;
    surf::surf_matrix4x4 get_view_matrix( ) const ;

//    void set_buffer( const surf_vbuffer_ptr& buffer ) ;
//    void set_buffer( const surf_ibuffer_ptr& buffer ) ;
    void set_shader( const surf_shader_program_ptr& shader ) ;

    void setup_depth_test( bool enable_test, bool enable_write ) ;
    void set_depth_offset( surf::surf_val factor, surf::surf_val units) ;
    void set_face_cull( bool enable ) ;
    void set_color_mask(const bool red, const bool green, const bool blue, const bool alpha) ;

    void    begin_marked_group(const char* name) ;
    void    end_marked_group(const char* name) ;
    const surf::surf_vector2& get_far_distance() const  { return m_far_distance; }

    void draw_debug_rect( const surf_point& point, const surf_size& size,
                          const surf_color& color = surf_color( 0, 200./255., 0, 1. ));

    void set_render_children(bool val) { m_render_children = val; }
    bool get_render_children() const { return m_render_children; }

private:
    surf_graphics_server    &m_server;
    surf_render_interface*  m_render_ctx;
    surf_transform m_transform;
    surf_image_ptr    brush_image;
    surf_brush_mode    brush_mode;
    surf_rect       m_brush_region;
    surf_color    m_color;
    bool m_clip_enabled;
    bool m_brush_region_set;
    surf_rect m_clip_rect;
    friend class surf_rendertarget;
    friend class surf_image;
    friend class surf_font;
    friend class surf_curve;
    friend class surf_curve3d;
    friend class surf_billboard;
    friend class surf_mesh;
    surf_rendertarget*    m_current_target;
    surf_nsize          screen_size;
    void    reset_to_2d() ;
    surf::surf_val  m_crnt_line_width;
    surf::surf_vector2  m_far_distance;
    bool m_render_children = true;
};

END_NAMESPACE_SURF
