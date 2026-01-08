#ifndef SURF_RENDERTARGET_IMPL_H_INCLUDED
#define SURF_RENDERTARGET_IMPL_H_INCLUDED
#include "../surf_defs.h"
#include "surf_render_interface.h"

NAMESPACE_SURF

class surf_rendertarget_impl {
public:
    surf_rendertarget_impl( surf_graphics_server* server, surf_pixel_format f, unsigned int width, unsigned int height);
    virtual ~surf_rendertarget_impl();
    void memory_allocated( surf_ddword amount );
    
    virtual void bind() = 0;
    virtual void unbind( bool final ) = 0;
    
    virtual void get_raw_data( unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data ) = 0;
    virtual void get_raw_data( unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data, surf_pixel_format format ) = 0;
    
    virtual void discard(bool color, bool depth) = 0;
    virtual void clear(float r,float g,float b,float a, bool depth, float depth_val) = 0;
    virtual void set_external_image( const surf_image_ptr& image ) = 0;
    virtual void reset_matrix() = 0;
    surf_render_interface*  render_context;
    surf_image_ptr          image;

    unsigned int width;
    unsigned int height;

protected:
    surf_pixel_format       m_format;
    surf_ddword             m_memory;
    
private:
    surf_graphics_server*   m_server;
};

END_NAMESPACE_SURF
#endif /*SURF_RENDERTARGET_IMPL_H_INCLUDED*/
