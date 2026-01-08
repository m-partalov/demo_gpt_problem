#ifndef SURF_GL_RENDERTARGET_H_INCLUDED
#define SURF_GL_RENDERTARGET_H_INCLUDED

#include "../surf_config.h"
#ifdef USE_OPENGL_RENDER

#ifndef SURF_INCLUDED_FROM_SERVER
#error "This file must be not used directly"
#endif
#include "surf_batching.h"
#include "../surf_rendertarget_impl.h"

NAMESPACE_SURF_GL

class surf_rendertarget_opengl_impl: public surf_rendertarget_impl
{
public:
    surf_rendertarget_opengl_impl( GLuint w, GLuint h,surf_image_ptr img,surf_pixel_format format, surf_graphics_server* server);
    ~surf_rendertarget_opengl_impl() override;
    bool create(GLuint texture_id = 0, bool enable_depth = false);
    bool check_status();
    
    void set_external_image( const surf_image_ptr& image ) override;
    
    void reset_matrix() override;
    void bind() override;
    void unbind(bool final) override;
    
    void get_raw_data( unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data) override;
    void get_raw_data( unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data,
                      surf_pixel_format format ) override;
    void discard(bool color, bool depth) override;
    void clear(float red, float green, float blue, float alpha, bool depth,float depth_val) override;
private:
    GLint m_old_viewport[4] = {0};
    /// generated
    GLuint framebuffer;
    GLuint renderbuffer;
    GLuint depth_renderbuffer;
    /// stored state
    GLuint attached_framebuffer;
};

END_NAMESPACE_SURF_GL

#endif /*USE_OPENGL_RENDER*/

#endif /*SURF_GL_RENDERTARGET_H_INCLUDED*/
