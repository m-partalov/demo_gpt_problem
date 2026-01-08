#pragma once
#include "../surf_config.h"

#ifdef USE_OPENGL_RENDER
#include "../surf_texture.h"

NAMESPACE_SURF_GL

/**
  * @file surf_gl_texture.h
  */

/// opengl texture management wrapper
class surf_gl_texture : public surf_texture
{
    public:
    
        explicit surf_gl_texture(surf::surf_pixel_format fmt);
        ~surf_gl_texture() override;
        unsigned int get_id() const  { return m_id; }

        void create_compressed(const surf::surf_image_info& info) override;
        
        void allocate(unsigned int w, unsigned int h, const void *data) override;
    
        void update(unsigned int x, unsigned int y, unsigned int w, unsigned int h, const void *data) override;
    
        void* lock() override { return 0; }
        void unlock() override { }
    
        void complete_upload() override;
    
        surf::surf_pixel_format get_format() const { return m_format; }
    
        void mark_name( const char* name ) override;
    
        void set_tile_flags( surf_tile_flags flags ) override;
        void set_filtering( surf_gl_image_filtering flags ) override;
        surf_gl_image_filtering check_filtering( surf_gl_image_filtering f ) override;
    
    protected:
    
        // prohibit copying
    
        surf_gl_texture(const surf_gl_texture&);
        surf_gl_texture const &operator=(surf_gl_texture const&);

        // class members
    
        unsigned int    m_id;
};

typedef sstl::intrusive_ptr<surf_gl_texture> surf_gl_texture_ptr;

END_NAMESPACE_SURF_GL

// ----------------------------------------------------------------------------------------------

#endif
