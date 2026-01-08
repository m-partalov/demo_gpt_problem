#ifndef SURF_METAL_SERVER_H_INCLUDED
#define SURF_METAL_SERVER_H_INCLUDED

#include "surf/surf_gl.h"
#include "../surf_config.h"
#ifdef USE_METAL_RENDER

NAMESPACE_SURF_METAL

class surf_metal_server : public surf_graphics_server {
public:
    surf_metal_server(  surf_image_loader &l, surf_font_loader &f, surf::surf_smile_service_ptr smile_service );
    ~surf_metal_server( );
    
    /// implementaiont
protected:
    virtual void init_system() override;
    virtual surf_render_interface* get_render_interface() override;
    virtual const surf_render_interface* get_render_interface() const override;
public:
    virtual surf_render_api get_api() const override;
    
    void init() { surf_graphics_server::init(); }
    
    virtual void    finish() override;
    
    virtual surf_ibuffer_ptr    create_ibuffer( const void* data, size_t size , surf_primitives_type prim_type)  override;
    virtual surf_vbuffer_ptr    create_vbuffer( const void* data, size_t size )  override;
    virtual surf_uniforms_buffer_ptr create_uniforms_buffer( size_t size )  override;
    
    virtual surf_mesh_ptr create_mesh( const surf_string& name ) override;
    
    virtual surf_fshader_ptr    create_fshader( const surf_string& name ) override;
    virtual surf_vshader_ptr    create_vshader( const surf_string& name ) override;
    virtual surf_shader_program_ptr create_shader_program( const surf_string& name ) override;
    
    virtual surf_rendertarget_ptr create_target( surf_dword w, surf_dword h, surf_pixel_format format, surf_rendertarget_mode mode ) override;
    
    
    virtual bool is_compressed_format_supported( surf_compressed_texture_format fmt ) const  override;
    virtual bool is_feature_supported( surf_render_feature feature ) const  override;
    
};

END_NAMESPACE_SURF_METAL
#endif /*USE_METAL_RENDER*/
#endif /*SURF_METAL_SERVER_H_INCLUDED*/
