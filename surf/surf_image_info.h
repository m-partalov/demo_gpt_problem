#ifndef SURF_IMAGE_INFO_H_INCLUDED
#define SURF_IMAGE_INFO_H_INCLUDED

#include "surf_defs.h"
#include "sstl/sstl_buffer.h"

NAMESPACE_SURF


struct surf_image_info {
    
    surf_image_info() :
    size(0,0),
    scale(1.0f),
    compressed(surf_compressed_texture_none),
    has_mips(false),
    m_postprocess_aplied(false),
    format(surf_pixel_format_unknown)
    {
        
    }
    ~surf_image_info() {
    }
    
    const surf_byte* get_data() const {
        return m_data ? m_data->data() : 0;
    }
    
    surf_byte* get_data() {
        return m_data ? m_data->data() : 0;
    }
    
    size_t get_data_size() const { return m_data ? m_data->size() : 0; }
    
    void set_data( const sstl::sstl_buffer_ptr& buffer ) {
        m_data = buffer;
    }
    void assign_data( const surf::surf_byte* data, size_t size );
    
    surf_nsize  size;
    surf_pixel_format   format;
    surf_val    scale;
    surf_compressed_texture_format  compressed;
    bool has_mips;
    
    bool need_postprocess() const { return !m_postprocess_aplied; }
    void mark_postprocessed() { m_postprocess_aplied = true; }
private:
    
    sstl::sstl_buffer_ptr  m_data;
    
    bool m_postprocess_aplied;
    
    surf_image_info(const surf_image_info&);
    surf_image_info& operator = (const surf_image_info&);
};
typedef sstl::shared_ptr<surf_image_info> surf_image_info_ptr;

END_NAMESPACE_SURF

#endif /*SURF_IMAGE_INFO_H_INCLUDED*/
