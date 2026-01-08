#ifndef SURF_RENDER_INTERFACE_H_INCLUDED
#define SURF_RENDER_INTERFACE_H_INCLUDED

#include "surf_config.h"
#include "../surf_matrix4.h"
#include "../surf_transform2d.h"

NAMESPACE_SURF

class surf_texture;
typedef sstl::intrusive_ptr<surf_texture> surf_texture_ptr;

struct surf_render_interface {
    virtual unsigned int pop_flush_counter()=0;
    surf_transform          crnt_transform;
    const surf_viewport*    crnt_viewport;
    surf_blend_type         crnt_blend_type;
    surf_matrix4x4          crnt_view_matrix;
    
    struct workarounds {
        bool    flush_data;
        int     flush_data_submitted_limit;
        bool    pot_rt;
        bool    flush_tex_data;
        bool    disable_sampler_bias;
        workarounds();
    } workarounds_set;
    
    surf_render_interface() : crnt_viewport(0),crnt_blend_type(surf_blend_premultiplied) {}
    
    virtual bool is_need_invert_vertical_target_image() const = 0;
    
    virtual void begin_frame( const surf_nsize& size, bool draw ) = 0;
    virtual void end_frame( bool draw ) = 0;
    virtual void begin_marked_group( const char* ) = 0;
    virtual void end_marked_group(const char*) = 0;
    //virtual void begin_writeonly_rendering() = 0;
    //virtual void end_writeonly_rendering() = 0;
    virtual void clear(const surf_color &clr, bool depth, float depth_val) = 0;
    virtual void clear_depth( float depth_val ) = 0;
    virtual void clear_stencil( unsigned int mask, int val ) = 0;
    virtual void reset_to_2d() = 0;
    virtual void flush() = 0;
    
    
    
    virtual surf_texture_ptr create_texture( surf_pixel_format format ) = 0;
    virtual void release_texture( surf_texture_ptr& texture ) = 0;
    virtual void set_texture( const surf_texture_ptr& texture, bool is_font , bool premultiplied = true ) = 0;
    virtual void set_texture_unit( const surf_texture_ptr& texture, unsigned int slot ) = 0;
    virtual surf::surf_nsize calc_texture_size(const surf_nsize& size, bool allow_npot) const = 0;
    virtual bool check_error(const surf_string& texture_name, surf_pixel_format format) = 0;
    
    virtual void begin_shadow( const surf_color& color, const surf_size& offset ) = 0;
    virtual void end_shadow() = 0;
    virtual void push_shadow( ) = 0;
    virtual void pop_shadow( ) = 0;

    virtual void begin_draw_text() = 0;
    virtual void end_draw_text() = 0;
    virtual void draw_quad( const float* text_coords, const float* vertexes , const surf_image_corners_color* colors = 0 ) = 0;
    virtual void draw_quad_3d( const surf_vector2* text_coords, const surf_vector3* vertexes ) = 0;
    virtual void draw_quad_nc(float x, float y, float w, float h, float tx, float ty, float tw, float th) = 0;
    virtual void draw_quad_nc_gradient(float x, float y, float w, float h, float tx, float ty, float tw, float th, const surf_color& up_color, const surf_color& down_color) = 0;
    virtual void draw_quad(float x, float y, float w, float h, float tx, float ty, float tw, float th) = 0;
    virtual void draw_triangles( const surf_texture_ptr& texture, const surf_image_point* points, size_t amount ) = 0;
    virtual void draw_lines( const std::vector<surf_vector2>& data) = 0;
    virtual void draw_lines_3d( const std::vector<surf_vector3>& data ) = 0;
    virtual void draw_debug_text() = 0;
    virtual void draw_debug_rect(const surf_point& pos, const surf_size& size, const surf_color& clr) = 0;
    
    virtual void reset_matrix() = 0;
    
    virtual void set_stencil_test_enabled( bool enabled ) = 0;
    virtual bool get_stencil_test_enabled() = 0;
    virtual void set_stencil_func( surf_stencil_func func, int val, unsigned int mask ) = 0;
    virtual void set_stencil_mask( unsigned int mask ) = 0;
    virtual void set_stencil_op( surf_stencil_op fail, surf_stencil_op zfail, surf_stencil_op pass ) = 0;
    
    virtual void set_blend_enabled(bool enabled) = 0;
    virtual void set_blend_type( surf_blend_type type ) = 0;
    virtual void set_brush_mode(const float* coordinates, const surf_texture_ptr& tex, surf_brush_mode mode ) = 0;
    virtual void set_no_brush() = 0;
    virtual void set_viewport( const surf_viewport* view_port  ) = 0;
    virtual void set_line_width( float w ) = 0;
    virtual void set_clip_rect( bool enabled, const surf_nrect& rect ) = 0;
    virtual void set_color( const surf_color& color ) = 0;
    virtual void push_color( ) = 0;
    virtual void pop_color( ) = 0;
    virtual void set_depth_test( bool enable_test, bool enable_write ) = 0;
    virtual void set_polygon_offset( surf_val factor, surf_val units) = 0;
    virtual void set_face_cull( bool enable ) = 0;
    virtual void set_color_mask( bool red,  bool green,  bool blue,  bool alpha) = 0;
    virtual void set_projection_matrix( const surf_matrix4x4& m ) = 0;
    virtual void set_view_matrix( const surf_matrix4x4& m) = 0;
    virtual void set_alpha_test( bool enabled, surf_val value ) = 0;
    virtual bool is_alpha_test_enabled() const = 0;
    virtual surf_val get_alpha_test_ref_value() const = 0;
    virtual void set_line_smooth( bool enabled ) = 0;
    virtual void set_shader( const surf_shader_program_ptr& shader ) = 0;
    
    virtual surf_shader_program_ptr get_shader() const = 0;
    
    virtual size_t get_max_vertexes() const = 0;
    virtual size_t get_max_texture_units() const = 0;
    
    virtual bool    get_last_graphics_error(surf_string& error_msg) = 0;
    virtual bool    get_first_graphics_error(surf_string& error_msg) = 0;
    
};

END_NAMESPACE_SURF

#endif /*SURF_RENDER_INTERFACE_H_INCLUDED*/
