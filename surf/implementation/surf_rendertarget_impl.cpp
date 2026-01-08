#include "surf_rendertarget_impl.h"
#include "surf/surf_gl.h"
#include "surf_gl_image.h"

NAMESPACE_SURF

surf_rendertarget_impl::surf_rendertarget_impl( surf_graphics_server* server, surf_pixel_format format, unsigned int width, unsigned int height)
    : m_server(server)
    , m_memory(0)
    , m_format(format)
    , width(width)
    , height(height)
{
    render_context = m_server->get_render_interface();
    sstl_assert(render_context);
}


surf_rendertarget_impl::~surf_rendertarget_impl() {
    if (m_server)
        m_server->decrease_rendertarget_memory_usage(m_memory);
}

void surf_rendertarget_impl::memory_allocated( surf_ddword amount ) {
    if (m_server) {
        m_server->increase_rendertarget_memory_usage( amount );
    }
    m_memory += amount;
}





END_NAMESPACE_SURF
