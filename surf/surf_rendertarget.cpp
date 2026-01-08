#include "surf_rendertarget.h"
#include "implementation/surf_rendertarget_impl.h"
#include "surf_context.h"

NAMESPACE_SURF

surf_rendertarget::surf_rendertarget( surf_rendertarget_impl* impl , surf_val scale ) : m_impl(impl), m_scale(scale) {
}

surf_rendertarget::~surf_rendertarget() {
    delete m_impl;
}

surf_nsize surf_rendertarget::get_size() const {
    return surf_nsize( m_impl->width, m_impl->height );
}

/// size of target
surf_nsize  surf_rendertarget::get_raw_size() const
{
    return surf_nsize( m_impl->width, m_impl->height );
}

surf_nsize surf_rendertarget::get_image_size() const
{
    surf_nsize raw_size = get_raw_size();
    raw_size.cx = raw_size.cx / m_scale;
    raw_size.cy = raw_size.cy / m_scale;
    return raw_size;
}

void surf_rendertarget::bind(const surf_context_ptr & ctx) {
    sstl_assert(!ctx || ctx->m_current_target==0);
    m_impl->bind();
    if (ctx) {
        ctx->m_current_target = this;
        ctx->set_transform( surf_transform().scaled(m_scale) );
    } else {
        m_impl->render_context->crnt_transform = surf_transform().scaled(m_scale);
    }
}

void surf_rendertarget::unbind(const surf_context_ptr & ctx, bool final) {
    sstl_assert(!ctx || ctx->m_current_target==this);
    m_impl->unbind(final);
    if (ctx) {
        m_impl->render_context->crnt_transform = ctx->get_transform();
        ctx->m_current_target = 0;
    }
    m_impl->render_context->reset_matrix();
}

surf_image_ptr surf_rendertarget::get_image() const {
    return m_impl->image;
}

// get data ( 32 bpp : 4bytes per pixel )
void surf_rendertarget::get_raw_data( const surf_nrect& rect, surf_byte* buffer ) {
    m_impl->get_raw_data(rect.x,rect.y,rect.cx,rect.cy,buffer);
}

void surf_rendertarget::get_raw_data( const surf_nrect& rect, surf_byte* buffer, surf_pixel_format format ) {
    m_impl->get_raw_data(rect.x,rect.y,rect.cx,rect.cy,
                         buffer, format);
}

void surf_rendertarget::clear(const surf_color& clr, bool depth,surf_val depth_val ) {
    m_impl->render_context->flush();
    m_impl->clear(clr.r,clr.g,clr.b,clr.a, depth,depth_val);
}

void surf_rendertarget::discard(bool color,bool depth) {
    m_impl->render_context->flush();
    m_impl->discard(color, depth);
}

void surf_rendertarget::set_image(const surf_image_ptr &img)
{
    if (img) {
        m_impl->set_external_image(img);
    }
}

void surf_rendertarget::reset_matrix() {
    m_impl->reset_matrix();
}


END_NAMESPACE_SURF
