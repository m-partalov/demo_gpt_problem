#include "surf_metal_server.h"
#ifdef USE_METAL_RENDER


#include "surf_metal_shader.h"
#include "surf_metal_buffer.h"
#include "surf_metal_mesh.h"
#include "surf_metal_rendertarget.h"
#include "../surf_gl_image.h"

NAMESPACE_SURF_METAL

surf_metal_server::surf_metal_server( surf_image_loader &l, surf_font_loader &f, surf::surf_smile_service_ptr smile_service  ) : surf_graphics_server(l,f,smile_service) {
    init();
}

surf_metal_server::~surf_metal_server() {
    render_ctx.finish();
    render_ctx.deinit();
}

surf_render_api surf_metal_server::get_api() const {
    return surf_render_api_metal;
}


void surf_metal_server::init_system() {
    surf_info() << "Init Metal renderer";
    
    m_renderer = "Metal";
   
    //render_ctx.init_workarounds( );
}

surf_render_interface* surf_metal_server::get_render_interface() {
    return &render_ctx;
}

const surf_render_interface* surf_metal_server::get_render_interface() const {
    return &render_ctx;
}

void    surf_metal_server::finish() {
    
    render_ctx.finish();
}



surf_ibuffer_ptr    surf_metal_server::create_ibuffer( const void* data, size_t size , surf_primitives_type prim_type)  {
    render_ctx.flush();
    id<MTLBuffer> buffer = [render_ctx.m_impl.device newBufferWithBytes:data length:size options:MTLResourceOptionCPUCacheModeDefault];
    return surf_ibuffer_ptr(new surf_metal_ibuffer(size, prim_type, buffer));
}
surf_vbuffer_ptr    surf_metal_server::create_vbuffer( const void* data, size_t size )  {
    render_ctx.flush();
    id<MTLBuffer> buffer = [render_ctx.m_impl.device newBufferWithBytes:data length:size options:MTLResourceOptionCPUCacheModeDefault];
    return surf_vbuffer_ptr(new surf_metal_vbuffer(size, buffer));
}
surf_uniforms_buffer_ptr surf_metal_server::create_uniforms_buffer( size_t size )  {
    render_ctx.flush();
    id<MTLBuffer> buffer = [render_ctx.m_impl.device newBufferWithLength:size options:MTLResourceOptionCPUCacheModeDefault];
    return surf_uniforms_buffer_ptr( new surf_metal_ubuffer(size, buffer));
};

surf_mesh_ptr surf_metal_server::create_mesh( const surf_string& name ) {
    return surf_mesh_ptr(new surf_metal_mesh(name));
}

surf_fshader_ptr    surf_metal_server::create_fshader( const surf_string& /*name*/ ) {
    return surf_fshader_ptr(new surf_metal_fshader());
}
surf_vshader_ptr    surf_metal_server::create_vshader( const surf_string& /*name*/ ) {
    return surf_vshader_ptr(new surf_metal_vshader());
}
surf_shader_program_ptr surf_metal_server::create_shader_program( const surf_string& name ) {
    return surf_shader_program_ptr(new surf_metal_shader_program(name));
}

surf_rendertarget_ptr surf_metal_server::create_target( surf_dword w, surf_dword h, surf_pixel_format format, surf_rendertarget_mode mode ) {
    bool depht_buffer = mode & surf_rendertarget_enable_depth_buffer;
    if(depht_buffer)
        mode = surf_rendertarget_mode(mode ^ surf_rendertarget_enable_depth_buffer);
    
    
    surf::surf_val scale = 1.0f;
    if ( (mode == surf_rendertarget_mode_image_gui) ) {
        scale = 2.0f;
    }
    w = w*scale;
    h = h*scale;
    
    
    if (format == surf_pixel_format_rgb8) {
        format = surf_pixel_format_rgbx8;
    }
    
    surf_image_ptr img;
    surf_gl_image_ptr gl_img;
    if (mode!=surf_rendertarget_mode_target) {
        gl_img = new surf_gl_image("rendertarget", this);
        surf_metal_texture_ptr texture( new metal_target_texture(format) );
        texture->allocate(w, h, 0);
        if (!gl_img->create( texture, surf_nsize(int(w),int(h)), 1.0f / scale )) {
            return surf_rendertarget_ptr();
        }
        img.reset(new surf_image( this, gl_img ));
    }
    
    
    
    surf_metal_rendertarget_impl* impl =  new surf_metal_rendertarget_impl(w,h,format, this);
    if (!impl->create(img,depht_buffer) ) {
        delete impl;
        
        
        if ( format == surf_pixel_format_rgba4 ) {
            surf_info() << "try to change pixel format rgba4->rgba8";
            return create_target(w/scale, h/scale, surf_pixel_format_rgba8, surf_rendertarget_mode(mode | (depht_buffer?surf_rendertarget_enable_depth_buffer:0)));
        } else if (mode == surf_rendertarget_mode_target) {
            surf_info() << "try to create with texture ";
            return create_target(w/scale, h/scale, format, surf_rendertarget_mode_image);
        }
        
        return surf_rendertarget_ptr();
    }
    
    return surf_rendertarget_ptr( new surf_rendertarget( impl , scale ) );

}

bool surf_metal_server::is_compressed_format_supported( surf_compressed_texture_format fmt ) const {
    switch (fmt) {
        case surf_compressed_texture_none:
            return true;
        case surf_compressed_texture_PVRTC_2:
        case surf_compressed_texture_PVRTC_4:
            return true;
            break;
        default:
            break;
    }
    return false;
}
bool surf_metal_server::is_feature_supported( surf_render_feature feature ) const {
    switch (feature) {
        case surf_render_feature_alpha_test:
            return false;
            break;
            
        default:
            break;
    }
    return false;
}

static surf_batching b_;
surf_batching& render_ctx(b_);


END_NAMESPACE_SURF_METAL

#endif