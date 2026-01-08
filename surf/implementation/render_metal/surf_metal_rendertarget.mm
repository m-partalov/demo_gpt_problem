#include "../surf_config.h"
#if defined(USE_METAL_RENDER)

#define SURF_INCLUDED_FROM_SERVER
#include "surf_metal_rendertarget.h"
#include "../surf_gl_image.h"
#include "surf_metal_texture.h"


NAMESPACE_SURF_METAL

MTLPixelFormat convert_format( surf::surf_pixel_format fmt);

surf_metal_rendertarget_impl::surf_metal_rendertarget_impl(surf_dword w,
                                                  surf_dword h,
                                                  surf_pixel_format format,
                                                  surf_graphics_server* server) : surf_rendertarget_impl(server,format,w,h)
{
    m_ctx.render_pass = 0;
    m_ctx.command_buffer = 0;
    m_ctx._command_encoder = 0;
    m_ctx.format = format;
    m_ctx.have_depth = false;
    m_ctx.width = w;
    m_ctx.height =h;
    m_clear_called = false;
}

surf_metal_rendertarget_impl::~surf_metal_rendertarget_impl()
{
    [m_ctx.render_pass release];
    [m_ctx._command_encoder release];
    [m_ctx.command_buffer release];
}

void  surf_metal_rendertarget_impl::bind()
{
    render_ctx.flush();
    m_clear_called = false;
    render_ctx.set_render_ctx(&m_ctx);
    if (image)
        m_ctx.render_pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    reset_matrix();
}


void surf_metal_rendertarget_impl::unbind(bool final)
{
    render_ctx.flush();
    
    if (final)
    {
        if (!m_ctx._command_encoder && m_clear_called)
        {
            render_ctx.encoder();
        }
    }
    if (m_ctx._command_encoder && final)
    {
        [m_ctx._command_encoder endEncoding];
        [m_ctx._command_encoder release];
        
        if (image)
        {
            auto tex = sstl::dynamic_pointer_cast<metal_target_texture>(image->get_impl()->get_texture());
            if (tex)
                tex->update_buffer(m_ctx.command_buffer);
        }
        [m_ctx.command_buffer commit];
        [m_ctx.command_buffer release];
        m_ctx._command_encoder = nil;
        m_ctx.command_buffer = nil;
    }
    render_ctx.set_render_ctx(NULL);
}

bool surf_metal_rendertarget_impl::create( surf_image_ptr img, bool depth_buffer)
{
    m_ctx.render_pass = [[MTLRenderPassDescriptor renderPassDescriptor] retain];
    image = img;
    
    
    if (img == nullptr)
    {
        MTLTextureDescriptor* texture_descr = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:convert_format(m_ctx.format) width:m_ctx.width height:m_ctx.height mipmapped:NO];
        texture_descr.usage = MTLTextureUsageRenderTarget;
        texture_descr.storageMode = MTLStorageModeShared;
        m_ctx.render_pass.colorAttachments[0].texture = [render_ctx.m_impl.device newTextureWithDescriptor:texture_descr];
    }
    else
    {
        m_ctx.render_pass.colorAttachments[0].texture = sstl::static_pointer_cast<surf_metal_texture>(img->get_impl()->get_texture())->get_texture();
    }
    
    if (!depth_buffer)
    {
        
        m_ctx.render_pass.depthAttachment = nil;
        m_ctx.have_depth = false;
    }
    else
    {
        m_ctx.have_depth = true;
        MTLTextureDescriptor* texture_descr = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float width:m_ctx.width height:m_ctx.height mipmapped:NO];
        texture_descr.usage = MTLTextureUsageRenderTarget;
        texture_descr.storageMode = MTLStorageModePrivate;
        m_ctx.render_pass.depthAttachment.texture = [render_ctx.m_impl.device newTextureWithDescriptor:texture_descr];
    }
   
    
    return true;
}

void surf_metal_rendertarget_impl::discard(bool color, bool depth)
{
    if (color)
    {
        m_ctx.render_pass.colorAttachments[0].storeAction = MTLStoreActionDontCare;
        if (!m_ctx.have_depth)
            m_clear_called = false;
    }
    else
    {
        m_ctx.render_pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    }
    
    if (depth && m_ctx.have_depth)
    {
        m_ctx.render_pass.depthAttachment.storeAction = MTLStoreActionDontCare;
        if (color)
            m_clear_called = false;
    }
    else if (m_ctx.have_depth)
    {
        m_ctx.render_pass.depthAttachment.storeAction = MTLStoreActionStore;
    }

}

void surf_metal_rendertarget_impl::clear(float r,float g,float b,float a, bool depth,float depth_val)
{
    m_ctx.render_pass.colorAttachments[0].clearColor = MTLClearColorMake(r, g, b, a);
    m_ctx.render_pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    if (depth && m_ctx.have_depth)
    {
        m_ctx.render_pass.depthAttachment.clearDepth = depth_val;
        m_ctx.render_pass.depthAttachment.loadAction = MTLLoadActionClear;
    }
    m_clear_called = true;
}

void surf_metal_rendertarget_impl::reset_matrix()
{
    render_ctx.crnt_view_matrix = surf_matrix4x4::identity;
    
    render_ctx.p_matrix = surf_matrix4x4::ortho(0.0f, static_cast<float>(m_ctx.width), 0.0f, static_cast<float>(m_ctx.height), -1.0f, 1.0f);
    render_ctx.vp_matrix = render_ctx.m_depth_fix_matrix * render_ctx.p_matrix * render_ctx.crnt_view_matrix;
    m_ctx.viewport = {0., 0., static_cast<double>(m_ctx.width), static_cast<double>(m_ctx.height), 0., 1. };
    if (m_ctx._command_encoder)
    {
        [m_ctx._command_encoder setViewport:m_ctx.viewport];
    }
}

void surf_metal_rendertarget_impl::set_external_image( const surf_image_ptr& img)
{
    if (img)
    {
        image = img;
        m_ctx.render_pass.colorAttachments[0].texture = sstl::static_pointer_cast<surf_metal_texture>(img->get_impl()->get_texture())->get_texture();
    }
}

void surf_metal_rendertarget_impl::wait_sync() {
    render_ctx.flush();
    if (m_ctx._command_encoder)
    {
        [m_ctx._command_encoder endEncoding];
        [m_ctx._command_encoder release];
        [m_ctx.command_buffer commit];
        [m_ctx.command_buffer waitUntilCompleted];
        [m_ctx.command_buffer release];
        m_ctx.command_buffer = nil;
        m_ctx._command_encoder = nil;
    }
    render_ctx.set_render_ctx(NULL);
}

void surf_metal_rendertarget_impl::get_raw_data(unsigned int x,
                unsigned int y,
                unsigned int w,
                unsigned int h,
                void* data)
{
    wait_sync();
    sstl_assert(x>=0);
    sstl_assert(y>=0);
    sstl_assert((x+w)<=m_ctx.width);
    sstl_assert((y+h)<=m_ctx.height);
    MTLRegion region = MTLRegionMake2D(x, y, w, h);
    id<MTLTexture> texture = m_ctx.render_pass.colorAttachments[0].texture;
    if (!texture)
        return;
    NSUInteger bytesPerRow = w * get_format_bytes_per_pixel(m_ctx.format);
    if (m_ctx.format == surf_pixel_format_rgba8 || m_ctx.format == surf_pixel_format_rgbx8)
    {
        [texture getBytes:data bytesPerRow:bytesPerRow fromRegion:region mipmapLevel:0];
    }
}

void surf_metal_rendertarget_impl::get_raw_data(unsigned int x,
                                                unsigned int y,
                                                unsigned int w,
                                                unsigned int h,
                                                void* data,
                                                surf_pixel_format format)
{
    wait_sync();
    sstl_assert(x>=0);
    sstl_assert(y>=0);
    sstl_assert((x+w)<=m_ctx.width);
    sstl_assert((y+h)<=m_ctx.height);
    MTLRegion region = MTLRegionMake2D(x, y, w, h);
    id<MTLTexture> texture = m_ctx.render_pass.colorAttachments[0].texture;
    if (!texture)
        return;
    NSUInteger bytesPerRow = w * get_format_bytes_per_pixel(m_ctx.format);
    if (m_ctx.format == format)
    {
        [texture getBytes:data bytesPerRow:bytesPerRow fromRegion:region mipmapLevel:0];
    }
}



END_NAMESPACE_SURF_METAL

#endif
