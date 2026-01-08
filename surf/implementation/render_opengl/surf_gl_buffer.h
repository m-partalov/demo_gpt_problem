#ifndef SURF_GL_BUFFER_H_INCLUDED
#define SURF_GL_BUFFER_H_INCLUDED

#include "../surf_config.h"
#ifdef USE_OPENGL_RENDER

#define SURF_INCLUDED_FROM_SERVER
#include "surf_batching.h"

NAMESPACE_SURF_GL

class surf_gl_vbuffer : public surf_vbuffer {
public:
    GLuint  buffer;
    explicit surf_gl_vbuffer( GLuint b, size_t size ) : surf_vbuffer(size),buffer(b) {}
    ~surf_gl_vbuffer() override {
        destroy();
    }
    virtual void bind();
    virtual void destroy();
    void set_debug_name(const char*) override {}
};

class surf_gl_ibuffer : public surf_ibuffer {
public:
    GLuint  buffer;
    explicit surf_gl_ibuffer( GLuint b, size_t size , surf_primitives_type t ) : surf_ibuffer(size,t),buffer(b) {}
    ~surf_gl_ibuffer() override {
        destroy();
    }
    virtual void bind();
    virtual void destroy();
    void set_debug_name(const char*) override {}
};

class surf_gl_ubuffer : public surf_uniforms_buffer {
    
public:
    sstl::sstl_buffer   m_data;
    explicit surf_gl_ubuffer(  size_t size ) : surf_uniforms_buffer(size) {
        m_data.resize( size );
    }
    ~surf_gl_ubuffer() override {
        destroy();
    }
    virtual void bind() {
    }
    virtual void destroy() {
    }
    
    void* lock(bool) override {
        return m_data.data();
    }
    
    void unlock() override {
        
    }
    void set_debug_name(const char*) override {}
};


END_NAMESPACE_SURF_GL

#endif /*USE_OPENGL_RENDER*/

#endif /*SURF_GL_BUFFER_H_INCLUDED*/
