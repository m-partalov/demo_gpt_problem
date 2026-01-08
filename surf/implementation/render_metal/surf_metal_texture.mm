//
//  surf_gl_texture.cpp
//  West3D
//
//  Created by Andrey Naboka on 03/09/15.
//
//

#include "../surf_config.h"
#if defined(USE_METAL_RENDER)

#include "surf_metal_texture.h"
#include "surf_metal_batching.h"
#include "metal_hardware.h"
#import <Metal/Metal.h>

NAMESPACE_SURF_METAL

id<MTLDevice> surf_metal_texture::get_device() {
    return render_ctx.m_impl.device;
}

MTLPixelFormat convert_format( surf::surf_pixel_format fmt) {
    switch (fmt)
    {
        case surf::surf_pixel_format_rgba8:
            return MTLPixelFormatRGBA8Unorm;
            break;
        case surf::surf_pixel_format_rgba8_direct:
            return MTLPixelFormatRGBA8Unorm;
            break;
        case surf::surf_pixel_format_rgba4:
            return  MTLPixelFormatABGR4Unorm;
            break;
        case surf::surf_pixel_format_rgb565:
            return MTLPixelFormatB5G6R5Unorm;
            break;
        //case surf::surf_pixel_format_rgb8:
        //    return MTLPixelFormatBGRA8Unorm;
        //    break;
        case surf::surf_pixel_format_rgbx8:
            return MTLPixelFormatRGBA8Unorm;
            break;
        case surf::surf_pixel_format_a8:
            return MTLPixelFormatA8Unorm;
            break;
        default:
            sqc_assert(false);
            break;
    }
    return MTLPixelFormatRGBA8Unorm;
}

surf_metal_texture::surf_metal_texture(surf_pixel_format fmt) : surf_texture(fmt), texture(nil),sampler(nil),m_tile(surf::tile_flag_none),m_filter(surf::surf_gl_image_filtering_linear)
{
    update_sampler();
}

surf_metal_texture::~surf_metal_texture()
{
    [texture release];
}


void surf_metal_texture::update_sampler() {
     sampler = render_ctx.get_sampler(m_tile,is_have_mips(),m_filter);
}

using namespace surf;

MTLPixelFormat get_compressed_format( surf_image_info const &image_info )
{
    switch (image_info.compressed) {
        case surf_compressed_texture_PVRTC_2:
            if (image_info.format == surf_pixel_format_rgb8)
                return MTLPixelFormatPVRTC_RGB_2BPP;
            else if (image_info.format == surf_pixel_format_rgba8)
                return MTLPixelFormatPVRTC_RGBA_2BPP;
            else {
                sstl_assert(false && "unexpected bpp");
            }
            break;
        case surf_compressed_texture_PVRTC_4:
            if (image_info.format == surf_pixel_format_rgb8)
                return MTLPixelFormatPVRTC_RGB_4BPP;
            else if (image_info.format == surf_pixel_format_rgba8)
                return MTLPixelFormatPVRTC_RGBA_4BPP;
            else {
                sstl_assert(false && "unexpected bpp");
            }
            break;
        case surf_compressed_texture_ETC1:
            if (image_info.format == surf_pixel_format_rgb8)
                return MTLPixelFormatETC2_RGB8;
            else {
                sstl_assert(false && "unexpected bpp");
            }
        case surf_compressed_texture_PVRTC2_2:
            sstl_assert(false && "unexpected bpp");
            break;
        case surf_compressed_texture_PVRTC2_4:
            sstl_assert(false && "unexpected bpp");
            break;
        case surf_compressed_texture_ATC_interpolated:
            sstl_assert(false && "unexpected bpp");
            break;
        case surf_compressed_texture_ATC:
            sstl_assert(false && "unexpected bpp");
            break;
        default:
            sstl_assert(false && "unexpected format");
            break;
    }
    return MTLPixelFormatInvalid;
}

void surf_metal_texture::allocate(unsigned int w, unsigned int h, const void *data)
{
    const bool valid_size = w && h;
    sqc_assert(valid_size);
    
    id <MTLDevice> device = render_ctx.m_impl.device;
    
    MTLPixelFormat pixel_format = convert_format(get_format());
    
    
    
    
    NSUInteger bytesPerRow = surf::get_format_bytes_per_pixel(get_format()) * w;
    
    MTLTextureDescriptor *textureDescriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pixel_format
                                                                                                 width:w
                                                                                                height:h
                                                                                             mipmapped:NO];
    
    
    
    if (texture)
    {
        [texture release];
    }
    
    textureDescriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    texture = [device newTextureWithDescriptor:textureDescriptor];
    
    if (texture)
    {
        if (data)
        {
            MTLRegion region = MTLRegionMake2D(0, 0, w, h);
            [texture replaceRegion:region mipmapLevel:0 withBytes:data bytesPerRow:bytesPerRow];
        }
        m_raw_size.cx = w;
        m_raw_size.cy = h;
    }
}

void surf_metal_texture::release_texture(){
    
}

void surf_metal_texture::create_compressed(const surf::surf_image_info& info) {
    sstl_assert(!texture);
    size_t tex_size = get_compressed_size(info.compressed,info.size,info.format);
    const surf_byte* data = info.get_data();
    
    
    m_format = info.format;
    MTLTextureDescriptor* textureDescriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat: get_compressed_format(info) width:info.size.cx height:info.size.cy mipmapped:info.has_mips ? YES : NO];
    
    textureDescriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    
    texture = [render_ctx.m_impl.device newTextureWithDescriptor:textureDescriptor];
    NSUInteger bytesPerRow = 0;//get_compressed_size(info) / info.size.cy;
    MTLRegion region = MTLRegionMake2D(0, 0, info.size.cx, info.size.cy);
    [texture replaceRegion:region mipmapLevel:0 withBytes:data bytesPerRow:bytesPerRow];
   
    m_raw_size = info.size;
    
    data += tex_size;
    size_t total_size = tex_size;
    
    if (info.has_mips) {
        int mip_level = 0;
        
        surf_nsize size = info.size;
        
        while (total_size<info.get_data_size()) {
            size.cx /= 2;
            size.cy /= 2;
            if (size.cx<1) size.cx = 1;
            if (size.cy<1) size.cy = 1;
            mip_level += 1;
            size_t mip_size = get_compressed_size(info.compressed,size,info.format);
            NSUInteger bytesPerRow = 0;//get_compressed_size(info) / info.size.cy;
            MTLRegion region = MTLRegionMake2D(0, 0, size.cx, size.cy);
            [texture replaceRegion:region mipmapLevel:mip_level withBytes:data bytesPerRow:bytesPerRow];
            
            data += mip_size;
            total_size += mip_size;
            if (size.cx == 1 && size.cy == 1)
                break;
        }
        m_have_mips = true;
    }
    
    update_sampler();
}

void surf_metal_texture::mark_name( const char* name) {
    if (texture) {
        texture.label = [NSString stringWithUTF8String:name];
    }
}

void surf_metal_texture::update(unsigned int x, unsigned int y, unsigned int w, unsigned int h, const void *data)
{
    const bool valid_size = w && h;
    sqc_assert(valid_size);
    
    if (!data)
    {
        surf_error() << "Data for update texture is null";
        return;
    }
    if(!texture)
    {
        surf_error() << "Data for update texture m_impl->texture is null";
    }
    
    
    unsigned long current_width = [texture width];
    unsigned long current_height = [texture height];
    
    if (current_height < h || current_width < w)
    {
        return;
    }
    
    NSUInteger bytesPerRow = surf::get_format_bytes_per_pixel(m_format) * w;
    
    MTLRegion region = MTLRegionMake2D(x, y, w, h);
    
    try {
        [texture replaceRegion:region mipmapLevel:0 withBytes:data bytesPerRow:bytesPerRow];
    } catch (...) {
        surf_error() << "Can't update texture ";
        return;
    }
}

void surf_metal_texture::bind(unsigned long index)
{
    id<MTLRenderCommandEncoder> encoder = render_ctx.encoder();
    if (!encoder) return;
    if (texture && sampler)
    {
        [encoder setFragmentTexture:texture atIndex:index];
        [encoder setFragmentSamplerState:sampler atIndex:index];
    } else {
        [encoder setFragmentTexture:render_ctx.m_empty_image->texture atIndex:index];
    }
}

void* surf_metal_texture::lock()
{
    if (!texture)
        return 0;
    return NULL;
}

void surf_metal_texture::unlock()
{
    
}

surf_gl_image_filtering surf_metal_texture::check_filtering( surf_gl_image_filtering f ) {
    return f;
}

void surf_metal_texture::set_filtering(surf::surf_gl_image_filtering filtering)
{
    m_filter = filtering;
    update_sampler();
}

void surf_metal_texture::set_tile_flags(surf::surf_tile_flags tile)
{
    m_tile = tile;
    update_sampler();
}

metal_target_texture::~metal_target_texture() {
    if (buffer) {
        [buffer release];
        buffer = 0;
    }
}

void metal_target_texture::bind(unsigned long index) {
    if (buffer) {
        [buffer release];
        buffer = 0;
    }
    surf_metal_texture::bind(index);
}

void metal_target_texture::update_buffer( id<MTLCommandBuffer> b ) {
    [buffer release];
    buffer =[b retain];
}
END_NAMESPACE_SURF_METAL

#endif
