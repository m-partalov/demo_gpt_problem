#include "surf_image.h"
#include "surf_context.h"
#include "surf_rendertarget.h"
#include "implementation/surf_gl_image.h"

NAMESPACE_SURF

surf_image::surf_image(  surf_graphics_server* server, surf_gl_image_ptr p )
    : server(server)
    , impl( p )
{
}

surf_image::~surf_image() {
}

surf_dword  surf_image::get_memory_usage() const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl->get_memory();
#else
    return 0;
#endif
}


// TODO
surf_color surf_image::get_color( const surf_npoint& point ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    impl->render_ctx->flush();
    surf_nsize size = get_size();
    /// if outside point return transparent pixel
    if (point.x < 0) return surf_color(1,1,1,0);
    if (point.y < 0) return surf_color(1,1,1,0);
    if (point.x >size.cx) return surf_color(1,1,1,0);
    if (point.y >size.cy) return surf_color(1,1,1,0);
    if (server) {
        surf_rendertarget_ptr rendertarget = server->get_getpixel_target();
        if (rendertarget) {
            rendertarget->bind(surf_context_ptr());
            /// disable blending for getting pixels as is
            impl->render_ctx->set_blend_enabled(false);
            if (impl->render_ctx->is_need_invert_vertical_target_image()) {
                impl->draw( surf_rect(0,0,1,1),
                       surf_rect( int(point.x),int(point.y),1,1 ),tile_flag_none,0);
            } else {
                surf_size size = rendertarget->get_raw_size();
                impl->draw( surf_rect(0,size.cy-1,1,1),
                           surf_rect( int(point.x),int(point.y),1,1 ),tile_flag_none,0);
            }
            impl->render_ctx->flush();
            impl->render_ctx->set_blend_enabled(true);
            surf_byte buffer[ 4 ];
            rendertarget->get_raw_data( surf_nrect(0,0,1,1), buffer );
            rendertarget->unbind(surf_context_ptr());
            return surf_byte_color(buffer[0],buffer[1],buffer[2],buffer[3]);
        }
    }
#endif
    return surf_color();
}

//void surf_image::to_vector( std::vector<surf_color> &result, const surf_nsize &to_size, const surf_nrect &from_rect )
//{
//#ifndef SQC_OBJECT_DISABLE_DRAWING
//    gl.flush();
//    if (server)
//    {
//        surf_rendertarget_ptr target = server->create_target( to_size.cx, to_size.cy, surf_pixel_format_rgba8, surf::surf_rendertarget_mode_target );
//
//        if ( target )
//        {
//            const surf::surf_transform old_trans = gl.GetTransform();
//
//            target->bind(surf_context_ptr());
//            /// disable blending for getting pixels as is
//            surf_gl_impl::set_blend_enabled(false);
//            //gl.SetColor( 1, 1, 1, 1 );
//            impl->draw( surf_rect( 0, 0, to_size.cx, to_size.cy ),
//                       from_rect,
//                       tile_flag_none,
//                       0 );
//            surf_gl_impl::flush();
//            surf_gl_impl::set_blend_enabled(true);
//
//            std::vector<surf_byte> bytes( to_size.cx * to_size.cy * 4 );
//
//            target->get_raw_data( surf_rect( 0, 0, to_size.cx, to_size.cy ), &bytes[0] );
//            target->unbind( surf_context_ptr() );
//
//            // restore transform
//            gl.SetTransform(old_trans);
//
//            int sz = to_size.cx * to_size.cy;
//            result.resize( sz );
//
//            for( int i = 0; i < ( int )result.size(); ++i )
//            {
//                result[i].r = ( surf_val )bytes[i * 4] / 255.0f;
//                result[i].g = ( surf_val )bytes[i * 4 + 1] / 255.0f;
//                result[i].b = ( surf_val )bytes[i * 4 + 2] / 255.0f;
//                result[i].a = ( surf_val )bytes[i * 4 + 3] / 255.0f;
//            }
//        }
//    }
//#endif
//}


surf_nsize surf_image::get_size() const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl->get_size();
#else
    return surf_nsize();
#endif
}

bool    surf_image::is_downsampled() const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl->scale() > 1.1f;
#else
    return false;
#endif
}

//true if it has transparent (alpha == 0) pixels
bool surf_image::have_alpha() const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl->have_alpha_channel();
#else
    return false;
#endif
}

bool surf_image::premultiplied_alpha() const{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl->is_premultiplied_alpha();
#else
    return true;
#endif
}

void surf_image::draw( surf_context_ptr ctx,
          surf_point const &top_left,
          surf_point const &bottom_left,
          surf_point const &top_right,
          surf_point const &bottom_right,
          surf_rect const &rect_from,
          surf_draw_image_flags tile )
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    ctx->reset_to_2d();
    const surf_nsize size = impl->get_size();
    
    impl->draw( top_left, bottom_left, top_right, bottom_right, rect_from, tile );
#endif
}


void surf_image::draw( surf_context_ptr ctx, surf_rect const &rect,
                       surf_draw_image_flags tile_flag/* = tile_flag_none*/ )
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    const surf_nsize size = impl->get_size();
    ctx->reset_to_2d();
    
    const surf_rect   rect_from( 0, 0, size.cx, size.cy );
    
    if ( ctx->get_brush() ) {
        impl->render_ctx->set_blend_enabled( impl->have_alpha_channel() || ctx->get_brush()->impl->have_alpha_channel() || ctx->get_color().a<1.0f  );
    
        
        surf_rect *brush_region = 0;
        if (ctx->m_brush_region_set)
            brush_region = &ctx->m_brush_region;
        
        impl->draw_mask( ctx->get_brush()->impl,rect, rect_from, tile_flag, ctx->get_brush_offset(),
                        ctx->get_brush_mode(),
                        0, brush_region);
    } else {
        impl->render_ctx->set_blend_enabled( impl->have_alpha_channel() || ctx->get_color().a<1.0f  );
        impl->draw( rect, rect_from, tile_flag, 0 );
    }
#endif
}

void surf_image::draw( surf_context_ptr ctx, surf_point const &point, bool check_blend/* = true*/,
                       surf_draw_image_flags tile_flag/* = tile_flag_none*/ )
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    
    if(ctx)
    {
        ctx->reset_to_2d();
    }
    
    const surf_nsize    size = impl->get_size();
    const surf_rect     rect_to( point.x, point.y, size.cx, size.cy );
    const surf_rect     rect_from( 0, 0, size.cx, size.cy );

    
    if ( ctx && ctx->get_brush() ) {
        if( check_blend )
        {
            impl->render_ctx->set_blend_enabled( impl->have_alpha_channel() || ctx->get_brush()->impl->have_alpha_channel() || ctx->get_color().a<1.0f  );
        }
        surf_rect *brush_region = 0;
        if (ctx->m_brush_region_set)
            brush_region = &ctx->m_brush_region;
        
        impl->draw_mask( ctx->get_brush()->impl,rect_to, rect_from, tile_flag, ctx->get_brush_offset(),
                        ctx->get_brush_mode(),
                        0, brush_region);
    } else {
        if( check_blend )
        {
            impl->render_ctx->set_blend_enabled( impl->have_alpha_channel() || ( ctx && ctx->get_color().a<1.0f ) );
        }
        impl->draw( rect_to, rect_from, tile_flag, 0 );
    }
#endif
}

void surf_image::draw( surf_context_ptr ctx, surf_rect const &rect, surf_rect const &rect_from,
                       surf_draw_image_flags tile_flag/* = tile_flag_none*/ )
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (ctx) {
        ctx->reset_to_2d();
    }
  
 #ifdef SURF_DEBUG_LOWRES_TEXTURES
    surf::surf_color clr;
    if ( is_downsampled() ) {
        clr = ctx->get_color();
        ctx->set_color(clr*surf::surf_color(1.0,0.3,0.3,1.0));
    }
#endif
    if ( ctx && ctx->get_brush() ) {
        if (tile_flag & draw_ignoring_blend)
            impl->render_ctx->set_blend_enabled(false);
        else
            impl->render_ctx->set_blend_enabled( impl->have_alpha_channel() || ctx->get_brush()->impl->have_alpha_channel() || ( ctx->get_color().a<1.0f )  );
        
        surf_rect *brush_region = 0;
        if (ctx->m_brush_region_set)
            brush_region = &ctx->m_brush_region;
        
        impl->draw_mask( ctx->get_brush()->impl,rect, rect_from, tile_flag,ctx->get_brush_offset(),
                        ctx->get_brush_mode(),
                        0, brush_region);
    } else {
        if (tile_flag & draw_ignoring_blend)
            impl->render_ctx->set_blend_enabled(false);
        else
            impl->render_ctx->set_blend_enabled( impl->have_alpha_channel() || ( ctx && ctx->get_color().a<1.0f )  );
        impl->draw( rect, rect_from, tile_flag ,0 );
    }

#ifdef SURF_DEBUG_LOWRES_TEXTURES
    if ( is_downsampled() && ctx ) {
        ctx->set_color(clr);
    }
#endif
#endif
}
void surf_image::draw( surf_context_ptr ctx, const surf_rect& rect_to,
          const surf_rect& rect_from,
          const surf_image_corners_color& colors,
          surf_draw_image_flags tile/* = tile_flag_none*/ )
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    ctx->reset_to_2d();
    
    if (tile & draw_ignoring_blend)
        impl->render_ctx->set_blend_enabled(false);
    else
        impl->render_ctx->set_blend_enabled(true);
    
    if ( ctx->get_brush() ) {
        surf_rect *brush_region = 0;
        if (ctx->m_brush_region_set)
            brush_region = &ctx->m_brush_region;
    
        impl->draw_mask( ctx->get_brush()->impl,rect_to, rect_from, tile_flag_none,ctx->get_brush_offset(),
                        ctx->get_brush_mode(),
                        &colors, brush_region);
    }
    else
        impl->draw( rect_to, rect_from, tile_flag_none ,&colors);
#endif
}

void surf_image::draw( surf_context_ptr ctx, const surf_image_corners& dst,
                       const surf_image_corners& src,
                       surf_draw_image_flags tile/* = tile_flag_none*/ )
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    ctx->reset_to_2d();
    if (tile & draw_ignoring_blend)
        impl->render_ctx->set_blend_enabled(false);
    else
        impl->render_ctx->set_blend_enabled(impl->have_alpha_channel() || ( ctx && ctx->get_color().a<1.0f ));
    impl->draw( dst, src, tile ,0);
#endif
}

void surf_image::draw_triangles( surf_context_ptr ctx, const surf_image_points& points, bool blend ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    ctx->reset_to_2d();
    impl->render_ctx->set_blend_enabled(blend);
    impl->draw( points );
#endif
}


void surf_image::draw_with_mask( surf_context_ptr ctx,
                    surf_rect const &rect,
                    surf_point const &src_offset,
                    const surf_image_ptr& mask,
                    surf_draw_image_flags tile) {
    ctx->reset_to_2d();
    if ( mask ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        impl->render_ctx->set_blend_enabled(true);
        const surf_nsize size = mask->impl->get_size();
        const surf_rect   rect_from( 0, 0, size.cx, size.cy );
        
        surf_rect *brush_region = 0;
        if (ctx->m_brush_region_set)
            brush_region = &ctx->m_brush_region;
        
        mask->impl->draw_mask( impl, rect, rect_from, tile, surf::surf_point(-src_offset.x,src_offset.y),
                               (tile & draw_image_v_mirrored) ? surf_brush_mode_mask_alpha|surf_brush_mode_mirror_vertical : surf_brush_mode_mask_alpha,
                              0, brush_region);
#endif
    }
}

void surf_image::set_filtering( bool enabled , bool mipmaps ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    impl->render_ctx->flush();
    if (mipmaps) {
        impl->set_filtering( enabled ? surf_gl_image_filtering_linear_mipmap_linear : surf_gl_image_filtering_linear_mipmap_nearest );
    } else {
        impl->set_filtering( enabled ? surf_gl_image_filtering_linear : surf_gl_image_filtering_nearest );
    }
#endif
}

bool surf_image::set_image_data( surf_image_info const &image_info, surf_create_image_info const &create_info ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl && impl->set_image_data(image_info, create_info);
#else
    return false;
#endif
}
bool surf_image::reset_image_data(surf_image_info const &image_info) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl && impl->reset_image_data(image_info);
#else
    return false;
#endif
}

void surf_image::set_subimage_data( surf_byte const* data, int x, int y, int w, int h)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (impl) impl->set_subimage_data(data, x, y, w, h);
#endif
}

const surf_string& surf_image::get_name()
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (impl) return impl->get_texture_name();
#endif
    return empty_string;
}

void* surf_image::lock_image_memory()
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (impl) return impl->lock_image_memory();
#endif
    return 0;
}

void surf_image::unlock_image_memory()
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (impl) impl->unlock_image_memory();
#endif
}

surf_compressed_texture_format surf_image::compression() const {
    return
#ifndef SQC_OBJECT_DISABLE_DRAWING
    impl ? impl->compression() :
#endif
    surf_compressed_texture_none; }

void surf_image::override_have_alpha(bool have_alpha)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (impl) impl->override_have_alpha(have_alpha);
#endif
}


void surf_image::clear() {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (impl) impl->clear();
#endif
}
surf_nsize surf_image::get_raw_size() const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl ? impl->get_raw_size() : surf::surf_nsize();
#endif
    return surf_nsize();
}

int surf_image::get_format() const{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl ? impl->get_format() : 0;
#endif
    return 0;
}


END_NAMESPACE_SURF
