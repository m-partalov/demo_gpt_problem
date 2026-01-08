#include "../surf_config.h"
#if defined(USE_OPENGL_RENDER)

#define SURF_INCLUDED_FROM_SERVER
#include "surf_gl_rendertarget.h"
#include "../surf_gl_image.h"

NAMESPACE_SURF_GL

surf_rendertarget_opengl_impl::surf_rendertarget_opengl_impl( GLuint w, GLuint h,surf_image_ptr img,surf_pixel_format format, surf_graphics_server* server)
    : surf_rendertarget_impl(server,format,w,h)
    , framebuffer(0)
    , renderbuffer(0)
    , depth_renderbuffer(0)
    , attached_framebuffer(0)
{
    this->image = img;
}
surf_rendertarget_opengl_impl::~surf_rendertarget_opengl_impl()
{
    if (renderbuffer>0)
    {
        CHECK_GL_ERROR(SURF_glDeleteRenderbuffers(1, &renderbuffer));
    }
    if (framebuffer>0)
    {
        CHECK_GL_ERROR(SURF_glDeleteFramebuffers(1, &framebuffer));
    }
    if (depth_renderbuffer>0)
    {
        CHECK_GL_ERROR(SURF_glDeleteRenderbuffers(1, &depth_renderbuffer));
    }
}


bool surf_rendertarget_opengl_impl::create(GLuint texture_id , bool enable_depth)
{
    bool use_as_texture = bool(image);
    gl.flush();
    sstl_assert(m_memory == 0 && "already created");
    
    CHECK_GL_ERROR(SURF_glGenFramebuffers(1, &framebuffer));
    if (framebuffer == 0)
    {
        return false;
    }
    attached_framebuffer = gl.currentFramebuffer;
    
    CHECK_GL_ERROR(SURF_glBindFramebuffer(SURF_GL_FRAMEBUFFER, framebuffer));
    if (!use_as_texture)
    {
        CHECK_GL_ERROR(SURF_glGenRenderbuffers(1, &renderbuffer));
        if (renderbuffer==0)
        {
            surf_error() << "failed allocate renderbuffer";
            return false;
        }

        CHECK_GL_ERROR(SURF_glBindRenderbuffer(SURF_GL_RENDERBUFFER, renderbuffer));
        
        int bpp = 0;
        GLenum rformat = gl.SURF_RENDERBUFFER_FORMAT_RGBA8;
        switch (m_format)
        {
            case surf_pixel_format_rgba8:
                rformat = gl.SURF_RENDERBUFFER_FORMAT_RGBA8;
                bpp = 4;
                break;
            case surf_pixel_format_rgb8:
                rformat = gl.SURF_RENDERBUFFER_FORMAT_RGB8;
                bpp = 3;
                break;
            case surf_pixel_format_rgba4:
                rformat = gl.SURF_RENDERBUFFER_FORMAT_RGBA4;
                bpp = 2;
                break;
            case surf_pixel_format_rgb565:
                rformat = gl.SURF_RENDERBUFFER_FORMAT_RGB565;
                bpp = 2;
                break;
            default:
                surf_error() << "failed allocate renderbuffer, unknown format";
                sstl_assert( false && "unknown format" );
                return false;
        }
        
        CHECK_GL_ERROR(SURF_glRenderbufferStorage(SURF_GL_RENDERBUFFER, rformat, width, height));
        CHECK_GL_ERROR(SURF_glFramebufferRenderbuffer(SURF_GL_FRAMEBUFFER, SURF_GL_COLOR_ATTACHMENT0, SURF_GL_RENDERBUFFER, renderbuffer));
        
        memory_allocated( width * height * bpp );
    }
    else
    {
        CHECK_GL_ERROR(SURF_glFramebufferTexture2D(SURF_GL_FRAMEBUFFER, SURF_GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_id, 0));
    }
    
    if (enable_depth)
    {
        CHECK_GL_ERROR(SURF_glGenRenderbuffers(1, &depth_renderbuffer) );
        CHECK_GL_ERROR(SURF_glBindRenderbuffer(SURF_GL_RENDERBUFFER, depth_renderbuffer) );
        CHECK_GL_ERROR(SURF_glRenderbufferStorage(SURF_GL_RENDERBUFFER, gl.SURF_RENDERBUFFER_FORMAT_DEPTH_COMPONENT, width, height) );
        CHECK_GL_ERROR(SURF_glFramebufferRenderbuffer(SURF_GL_FRAMEBUFFER,SURF_GL_DEPTH_ATTACHMENT, SURF_GL_RENDERBUFFER,depth_renderbuffer));
        CHECK_GL_ERROR(SURF_glBindRenderbuffer(SURF_GL_RENDERBUFFER, 0) );
        memory_allocated( gl.get_depht_component_bytes() * width * height );
    }
    
    
    bool status = check_status();
    gl.currentFramebuffer = attached_framebuffer;
    CHECK_GL_ERROR(SURF_glBindFramebuffer(SURF_GL_FRAMEBUFFER, attached_framebuffer));
    
    return status;
}

void surf_rendertarget_opengl_impl::bind()
{
    glGetIntegerv(GL_VIEWPORT, m_old_viewport);
    
    gl.flush();
    gl.SetTexture(surf_gl_texture_ptr(),false);
    attached_framebuffer = gl.currentFramebuffer;
    
    //CHECK_GL_ERROR(glFlush());
    
    gl.currentFramebuffer = framebuffer;
    CHECK_GL_ERROR(SURF_glBindFramebuffer(SURF_GL_FRAMEBUFFER,framebuffer));
    GLenum fbo_status = SURF_glCheckFramebufferStatus(SURF_GL_FRAMEBUFFER);
    if (SURF_GL_FRAMEBUFFER_COMPLETE != fbo_status) {
        surf_string descr;
        GLES2::frameBufferInvalidTranslate(fbo_status, descr);
        surf_error() << "[fbo debug] [surf_rendertarget_opengl_impl::bind] framebuffer invalid, reason: " << descr;
    }
    reset_matrix();
    gl.SetBlendEnabled(false);
}

void surf_rendertarget_opengl_impl::unbind(bool final)
{
    gl.flush();
    //CHECK_GL_ERROR(glFlush());
    gl.SetTexture(surf_gl_texture_ptr(),false);
    gl.currentFramebuffer = attached_framebuffer;
    
    CHECK_GL_ERROR(SURF_glBindFramebuffer(SURF_GL_FRAMEBUFFER,attached_framebuffer));
    GLenum fbo_status = SURF_glCheckFramebufferStatus(SURF_GL_FRAMEBUFFER);
    if (SURF_GL_FRAMEBUFFER_COMPLETE != fbo_status) {
        surf_string descr;
        GLES2::frameBufferInvalidTranslate(fbo_status, descr);
        surf_error() << "[fbo debug] [surf_rendertarget_opengl_impl::unbind] framebuffer invalid, reason: "<< descr;
    }
    gl.SetBlendEnabled(false);
    
    glViewport(m_old_viewport[0], m_old_viewport[1], m_old_viewport[2], m_old_viewport[3]);
}

bool surf_rendertarget_opengl_impl::check_status()
{
    GLenum status = SURF_glCheckFramebufferStatus(SURF_GL_FRAMEBUFFER);
    if (status != SURF_GL_FRAMEBUFFER_COMPLETE)
    {
        surf_string descr;
        GLES2::frameBufferInvalidTranslate(status, descr);
        surf_error() << "[fbo debug] error creating rendertarget: " << width << "x" << height << ", format:" << m_format <<", status: " << descr << surf_endl();
    }
    return status == SURF_GL_FRAMEBUFFER_COMPLETE;
}

void surf_rendertarget_opengl_impl::set_external_image(const surf_image_ptr& img )
{
    if (img == image)
    {
        return;
    }
    
    if (gl.currentFramebuffer != framebuffer || image == nullptr )
    {
        sstl_assert(false && "operation not permitted in bound framebuffer");
        return;
    }
    
    surf_texture_ptr texture = img->get_impl()->get_texture();
    
    if (texture == nullptr)
    {
        return;
    }
    
    CHECK_GL_ERROR(SURF_glFramebufferTexture2D(SURF_GL_FRAMEBUFFER, SURF_GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                               static_cast<surf_gl_texture*>(texture.get())->get_id(), 0));
    
    image = img;
}

void surf_rendertarget_opengl_impl::reset_matrix()
{
    CHECK_GL_ERROR(glViewport(0, 0, width, height));
    gl.gl2.setOrthoMatrix(surf_nsize(width, height), gl.crnt_view_matrix);
}

void surf_rendertarget_opengl_impl::get_raw_data( unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data)
{
    gl.flush();
    //CHECK_GL_ERROR(glFlush());
    CHECK_GL_ERROR(glReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, data));
}

void surf_rendertarget_opengl_impl::get_raw_data( unsigned int x, unsigned int y, unsigned int w, unsigned int h, void* data,
                                                 surf_pixel_format format  )
{
    GLenum gl_format, gl_type;
    
    convert_to_gl_format(gl_format, gl_type, format);
    gl.flush();
    
    CHECK_GL_ERROR(glReadPixels(x, y, w, h, gl_format, gl_type, data));
#ifdef DEBUG
    GLenum error_code = glGetError();
    if (error_code != GL_NO_ERROR)
    {
        surf_error() << "failed to get render target data: " << " error = " << error_code << surf_endl();
    }
#endif
}

void surf_rendertarget_opengl_impl::discard(bool color, bool depth)
{
    gl.flush();
    
    if (gl.SURF_GL_discard_framebuffer_supported())
    {
        GLint count = 0;
        GLenum buffers[2];
        if (color)
        {
            buffers[count++] = SURF_GL_COLOR_ATTACHMENT0;
        }
        
        if (depth_renderbuffer>0 && depth)
        {
            buffers[count++] = SURF_GL_DEPTH_ATTACHMENT;
        }
        
        if (count>0)
        {
            SURF_GL_DISCARD_FRAMEBUFFER(SURF_GL_FRAMEBUFFER, count, buffers);
        }
    }
}

void surf_rendertarget_opengl_impl::clear(float red, float green, float blue, float alpha, bool depth, float depth_val)
{
    gl.flush();
    
    CHECK_GL_ERROR(glClearColor(red, green, blue, alpha));
    GLbitfield clearFlags = GL_COLOR_BUFFER_BIT;
    
    if (depth_renderbuffer!=0 && depth)
    {
        CHECK_GL_ERROR(glClearDepthf(depth_val));
        CHECK_GL_ERROR(glDepthMask(GL_TRUE) );
        clearFlags |= GL_DEPTH_BUFFER_BIT;
    }

    CHECK_GL_ERROR(glClear(clearFlags));
}

END_NAMESPACE_SURF_GL

#endif
