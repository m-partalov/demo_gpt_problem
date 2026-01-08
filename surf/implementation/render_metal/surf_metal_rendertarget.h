
#ifndef SURF_METAL_RENDERTARGET_H_INCLUDED
#define SURF_METAL_RENDERTARGET_H_INCLUDED

#include "../surf_config.h"


#include "../../surf_gl.h"
#include "surf_metal_batching.h"
#include "metal_hardware.h"
#include "surf_metal_texture.h"
#include "../surf_rendertarget_impl.h"

NAMESPACE_SURF_METAL

struct surf_metal_rendertarget_impl : public surf_rendertarget_impl {
    /// attributes
    
    struct render_context              m_ctx;
    bool    m_clear_called;
    
    void wait_sync();
    
    surf_metal_rendertarget_impl(surf_dword w, surf_dword h,surf_pixel_format format, surf_graphics_server* server);
    ~surf_metal_rendertarget_impl();
    bool create(surf_image_ptr img,bool depth_buffer);
    bool check_status() {
        return false;
    }
    
    void set_external_image( const surf_image_ptr& image ) override;
    void reset_matrix() override;
    void bind() override;
    void unbind(bool final) override;
    void bind_impl();
    
    void get_raw_data(unsigned int x,
                      unsigned int y,
                      unsigned int w,
                      unsigned int h,
                      void* data) override;
    
    void get_raw_data(unsigned int x,
                      unsigned int y,
                      unsigned int w,
                      unsigned int h,
                      void* data,
                      surf_pixel_format format) override;
    void discard(bool color, bool depth) override;
    void clear(float r,float g,float b,float a, bool depth,float depth_val) override;
    
   
};

END_NAMESPACE_SURF_METAL

#endif /*SURF_METAL_RENDERTARGET_H_INCLUDED*/

