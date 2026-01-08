#ifndef SURF_TEXTURE_H_INCLUDED
#define SURF_TEXTURE_H_INCLUDED

#include "surf_config.h"

NAMESPACE_SURF

class surf_texture : public sstl::intrusive_ref_counter {
protected:
    surf_pixel_format   m_format;
    surf_nsize          m_raw_size;
    bool                m_have_mips;
    surf_texture(surf_pixel_format fmt) : m_format(fmt),m_raw_size(1,1),m_have_mips(false) {}
public:
    
    bool is_have_mips() const { return m_have_mips; }
    
    const surf_nsize& get_size() const { return m_raw_size; }
    bool is_npot() const;
    surf_pixel_format get_format() const { return m_format; }
    virtual void mark_name( const char* name ) = 0;
    
    virtual void set_tile_flags( surf_tile_flags flags ) = 0;
    virtual void set_filtering( surf_gl_image_filtering flags ) = 0;
    virtual surf_gl_image_filtering check_filtering( surf_gl_image_filtering f ) = 0;
    
    
    virtual void create_compressed(const surf_image_info& info) = 0;
    
    virtual void allocate(unsigned int w, unsigned int h, const void *data) = 0;
    virtual void update(unsigned int x,unsigned int y,unsigned int w,unsigned int h, const void* data) = 0;
    virtual void complete_upload() = 0;
    
    
    virtual void* lock( ) = 0;
    virtual void unlock() = 0;
};

END_NAMESPACE_SURF

#endif /*SURF_TEXTURE_H_INCLUDED*/
