#include "surf_context.h"

#include "implementation/surf_gl_image.h"
#include "surf_3d_camera.h"
#include "surf_image.h"
#include "surf_rendertarget.h"

#include "implementation/lucida_console_regular_8.h"

NAMESPACE_SURF

surf_context::surf_context( surf_graphics_server &s , const surf_nsize& screen_size )
    : m_server( s )
    , m_color(1,1,1,1)
    , screen_size(screen_size)
    , m_brush_region_set(false)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx = m_server.get_render_interface();
#endif
    m_current_target = 0;
    m_clip_enabled = false;
    brush_mode = surf_brush_mode_unknown;
    m_crnt_line_width = 1.0;
}

surf_graphics_server &surf_context::server() {
    return m_server;
}


void surf_context::begin_frame(bool drawing) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_server.begin_frame( this , drawing);
    m_render_ctx->set_line_width( m_crnt_line_width );
#endif
}

void surf_context::end_frame(bool drawing) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->flush();
    m_server.end_frame( this , drawing );
#endif
}

void surf_context::store_state( surf_context_state &state ) const {
    state.color = m_color;
    state.transform = m_transform;
    state.clip_enabled = m_clip_enabled;
    state.clip_rect = m_clip_rect;
}

void surf_context::restore_state( surf_context_state const &state ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    set_color(state.color);
    set_transform( state.transform );
    if (state.clip_enabled) {
        m_clip_enabled = true;
        m_clip_rect = state.clip_rect;
        m_render_ctx->set_clip_rect(true,m_clip_rect);
    } else {
        reset_clip();
    }
#endif
}

void surf_context::set_color( surf_color const &color ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_color = color;
    m_render_ctx->set_color( color );
#endif
}


void surf_context::reset_color( surf_context_state const &state ) {
    set_color( state.color );
}


surf_point surf_context::get_brush_offset() const {
    return surf_point(0,0);
}

const surf_image_ptr& surf_context::get_brush() const {
    return brush_image;
}
void surf_context::set_texture_unit(const surf_texture_ptr& texture, unsigned int slot)
{
    m_render_ctx->set_texture_unit(texture, slot);
}





size_t surf_context::brush_supported() {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return m_render_ctx->get_max_texture_units()-1;
#else
    return 0;
#endif
}

void surf_context::set_brush( surf_image_ptr brush , surf_brush_mode mode ) {
    m_brush_region_set = false;
    if ( (mode & surf_brush_blend_mask) == surf_brush_mode_custom ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        m_render_ctx->flush();
        if (brush) {
            if (brush->impl->have_mips()) {
                brush->impl->set_filtering(surf_gl_image_filtering_linear_mipmap_nearest);
            } else {
                brush->impl->set_filtering(surf_gl_image_filtering_linear);
            }
            brush->impl->set_tile_flags(tile_flag_both);
            m_render_ctx->set_texture_unit(brush->impl->get_texture(), (mode & surf_brush_mode_unit_mask) >> surf_brush_mode_unit_offset);
        } else {
            m_render_ctx->set_texture_unit(surf_texture_ptr(),(mode & surf_brush_mode_unit_mask) >> surf_brush_mode_unit_offset);
        }
#endif
    } else {
        brush_image = brush;
        //brush_mode = mode;
    }
    brush_mode = mode;
}

void surf_context::set_brush( surf_image_ptr brush, surf_rect brush_region, surf_brush_mode mode) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    set_brush(brush, mode);
    m_brush_region = brush_region;
    if (brush) {
        m_brush_region *= 1.0f / brush->impl->scale();
    }
    m_brush_region_set = true;
#endif
}

surf_brush_mode surf_context::get_brush_mode() const {
    return brush_mode;
}
    



void surf_context::set_clip_rect( surf_rect const &rect ) {
    m_clip_enabled = true;
    surf_point bl = m_transform.transform( rect.bottom_left() );
    bl.x = int( bl.x + 0.5f);
    bl.y = int( bl.y + 0.5f);
    surf_point tr = m_transform.transform( rect.top_right() );
    tr.x = int( tr.x + 0.5f);
    tr.y = int( tr.y + 0.5f);
    m_clip_rect = surf_rect(bl.x,bl.y,tr.x-bl.x,tr.y-bl.y);
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_clip_rect(true, m_clip_rect);
#endif
}

void surf_context::reset_clip() {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_clip_rect(false, surf_nrect());
#endif
    m_clip_enabled = false;
}

void surf_context::set_width( surf_val v ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    static const surf_val R = 0.000001;
    if (std::abs(m_crnt_line_width - v) > R)
    {
        m_render_ctx->set_line_width(v);
        m_crnt_line_width = v;
    }
#endif
}

void surf_context::set_transform( const surf_transform& tr ) {
    m_transform = tr;
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->crnt_transform = tr;
#endif
}

//===

void surf_context::set_viewport( const surf_viewport* view_port ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_viewport( view_port );
    set_transform(surf_transform());
    if (view_port) {
        m_far_distance.x = 2.0f / logf(view_port->get_far_plane_distance() + 1.0f) * logf(2.0);
        m_far_distance.y = 1.0f;
    } else {
        m_far_distance.x = 0.0f;
        m_far_distance.y = 0.0f;
        if (m_current_target && m_current_target->m_impl) {
            m_current_target->reset_matrix();
        }
    }
#endif
}

void surf_context::debug_draw_text(const surf_point &point, const char* text) {
    
#ifdef DISABLE_DEBUG_TEXT
    return;
#endif
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    surf::surf_point pos = point;
    reset_to_2d();
    m_render_ctx->set_blend_enabled(true);
    m_render_ctx->draw_debug_text();
    static const float invW = 1.0f / lucida_console_regular_8_width;
    static const float invH = 1.0f / lucida_console_regular_8_height;
    while (*text) {
        size_t index = (size_t)*text;
        size_t count_chars = lucida_console_regular_8_chars_count;
        if (index < count_chars){
            const CharDef& ch = lucida_console_regular_8_chars[index];
            if (ch.a!=0) {
                m_render_ctx->draw_quad_nc(pos.x+ch.ox,pos.y-ch.h+ch.oy,ch.w,ch.h,invW*ch.x,invH*ch.y,invW*ch.w,invH*ch.h);
                pos.x+=ch.a;
            }
        }
        ++text;
    }
#endif
}




void    surf_context::begin_marked_group(const char* name) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->begin_marked_group(name);
#endif
}
void    surf_context::end_marked_group(const char* name) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->end_marked_group(name);
#endif
}


const surf_viewport* surf_context::get_viewport() const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return m_render_ctx->crnt_viewport;
#endif
    return NULL;
}

void surf_context::setup_depth_test( bool enable_test, bool enable_write ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_depth_test( enable_test , enable_write );
#endif
}

void surf_context::set_depth_offset( surf::surf_val factor, surf::surf_val units){
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_polygon_offset( factor, units );
#endif
}

void surf_context::set_face_cull( bool enable ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_face_cull( enable );
#endif
}

void surf_context::set_color_mask(const bool red, const bool green, const bool blue, const bool alpha) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_color_mask(red, green, blue, alpha);
#endif
}




void    surf_context::set_alpha_test( bool enabled, surf_val value ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_alpha_test( enabled, value);
#endif
}

bool surf_context::is_alpha_test_enabled() const
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return m_render_ctx->is_alpha_test_enabled();
#endif
    return false;
}
surf_val surf_context::get_alpha_test_ref_value() const
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return m_render_ctx->get_alpha_test_ref_value();
#endif
    return 0;
}

void surf_context::clear(const surf_color &clr, bool depth, float depth_val) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->flush();
    m_render_ctx->clear( clr, depth, depth_val );
#endif
}
void surf_context::clear_depth(float depth_val)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->flush();
    m_render_ctx->clear_depth( depth_val );
#endif
}

void surf_context::clear_stencil(unsigned int mask, int val)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->flush();
    m_render_ctx->clear_stencil(mask, val);
#endif
}

void surf_context::reset_to_2d() {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->reset_to_2d();
#endif
}


void surf_context::set_shader( const surf_shader_program_ptr& shader ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_shader( shader );
#endif
}

void surf_context::set_stencil_test_enabled(bool enabled)
{
#ifndef SQC_OBJECT_DISABLE_DRAWIN
    m_render_ctx->set_stencil_test_enabled(enabled);
#endif
}

bool surf_context::get_stencil_test_enabled()
{
#ifndef SQC_OBJECT_DISABLE_DRAWIN
    return m_render_ctx->get_stencil_test_enabled();
#else
    return false;
#endif
}

void surf_context::set_stencil_func(surf::surf_stencil_func func, int val, unsigned int mask)
{
#ifndef SQC_OBJECT_DISABLE_DRAWIN
    m_render_ctx->set_stencil_func(func, val, mask);
#endif
}

void surf_context::set_stencil_mask(unsigned int mask)
{
#ifndef SQC_OBJECT_DISABLE_DRAWIN
    m_render_ctx->set_stencil_mask(mask);
#endif
}

void surf_context::set_stencil_op(surf::surf_stencil_op fail, surf::surf_stencil_op zfail, surf::surf_stencil_op pass)
{
#ifndef SQC_OBJECT_DISABLE_DRAWIN
    m_render_ctx->set_stencil_op(fail, zfail, pass);
#endif
}

///
/// Get Blend Type
///
surf_blend_type surf_context::get_blend_type() const
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return m_render_ctx->crnt_blend_type;
#else
    return surf_blend_premultiplied;
#endif
}

///
/// Set Blend Type
///
void surf_context::set_blend_type(surf_blend_type value)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_blend_type(value);
#endif
}

void surf_context::set_blend_enabled(bool enable) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_blend_enabled(enable);
#endif
}

void surf_context::set_smooth( bool v ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->flush();
    m_render_ctx->set_line_smooth( v );
#endif
}


void surf_context::set_view_matrix( const surf::surf_matrix4x4& m ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_view_matrix(m);
#endif
}

void surf_context::set_proj_matrix( const surf::surf_matrix4x4& m ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_projection_matrix( m );
#endif
}


surf::surf_matrix4x4 surf_context::get_view_matrix( ) const
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return m_render_ctx->crnt_view_matrix;
#else
    return surf::surf_matrix4x4::identity;
#endif
}


surf_shader_program_ptr surf_context::get_shader() const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return m_render_ctx->get_shader();
#else
    return surf_shader_program_ptr();
#endif
}


void surf_context::draw_debug_rect( const surf_point& point, const surf_size& size, const surf_color& color )
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_server.get_render_interface()->reset_to_2d();
    m_server.get_render_interface()->draw_debug_rect( point, size, color );
#endif
}


END_NAMESPACE_SURF
