#pragma once

#include "surf_defs.h"
#include "surf_image.h"

NAMESPACE_SURF

struct surf_rendertarget_impl;
class surf_rendertarget : public surf_object {
public:
    surf_rendertarget(surf_rendertarget_impl* impl, surf_val scale );
    ~surf_rendertarget() override;

    /// size of target : deprecated
    surf_nsize  get_size() const;
    /// size of target
    surf_nsize  get_raw_size() const;
    /// image size with scale
    surf_nsize get_image_size() const;

    /// bind target
    void bind(const surf_context_ptr & ctx);
    /// unbind target
    void unbind(const surf_context_ptr & ctx, bool final = true);
    /// get data ( 32 bpp : 4bytes per pixel ).
    /// This is in fact a static method - the render target must be bind to the current context
    /// in order it would work ( use for bound target )
    void get_raw_data( const surf_nrect& rect, surf_byte* buffer );
    /// get data in a flexible format ( use for bound target )
    void get_raw_data( const surf_nrect& rect, surf_byte* buffer, surf_pixel_format format);
    /// get attached image, ( if exists )
    surf_image_ptr get_image() const;
    /// clear target ( use for bound target )
    void clear(const surf_color& clr, bool depth = false,surf_val depth_val = 1.0f);
    /// discard data ( use for bound target )
    void discard(bool color,bool depth);
    /// set external image ( use for bound target )
    void set_image(const surf::surf_image_ptr& img);

private:
    surf_rendertarget_impl*    m_impl;
    surf_val    m_scale;
    friend class surf_context;
    void reset_matrix();
};
typedef sstl::shared_ptr<surf_rendertarget> surf_rendertarget_ptr;


END_NAMESPACE_SURF


