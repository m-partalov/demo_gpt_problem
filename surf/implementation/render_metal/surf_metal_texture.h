//
//  surf_gl_texture.hpp
//  West3D
//
//  Created by Andrey Naboka on 03/09/15.
//
//

#ifndef SURF_METAL_TEXTURE_H_INCLUDED
#define SURF_METAL_TEXTURE_H_INCLUDED


#include "../surf_config.h"
#ifdef USE_METAL_RENDER

#include "../surf_texture.h"

#include <sstl/sstl_shared_ptr.h>

#ifdef __OBJC__
#import <Metal/Metal.h>
#endif

NAMESPACE_SURF_METAL

class surf_metal_texture : public surf_texture
{
public:
    
    explicit surf_metal_texture( surf::surf_pixel_format fmt);
    virtual ~surf_metal_texture();
    
    virtual void mark_name( const char* name ) override;

    void create_compressed(const surf_image_info& info) override;
   
    virtual void allocate(unsigned int w, unsigned int h, const void *data) override;

    virtual void update(unsigned int x,unsigned int y,unsigned int w,unsigned int h, const void* data) override;

    virtual void* lock() override;
    virtual void unlock() override;


    virtual void bind(unsigned long index = 0);

    virtual void complete_upload() override {}

    virtual surf_gl_image_filtering check_filtering( surf_gl_image_filtering f ) override;
    void set_tile_flags(surf_tile_flags tile) override;
    void set_filtering(surf_gl_image_filtering filtering) override;
  
    void update_sampler();
    void release_texture();
   
    
#ifdef __OBJC__
    id<MTLTexture> get_texture() { return texture; }
#endif
    
protected:
#ifdef __OBJC__
    id<MTLTexture> texture;
    id<MTLSamplerState> sampler;
    static id<MTLDevice> get_device();
#else
    struct MTLTexture* texture;
    struct MTLSamplerState* sampler;
#endif
    
    
protected:
    surf::surf_tile_flags m_tile;
    surf::surf_gl_image_filtering   m_filter;
    
    surf_metal_texture(const surf_metal_texture&);
    surf_metal_texture const &operator=(surf_metal_texture const&);
   
};

class metal_target_texture : public surf_metal_texture {
public:
    explicit metal_target_texture(surf_pixel_format fmt) : surf_metal_texture(fmt) , buffer(0) {}
    ~metal_target_texture();
    
#ifdef __OBJC__
    id<MTLCommandBuffer> buffer;
    void update_buffer( id<MTLCommandBuffer> b );
#else
    struct MTLCommandBuffer* buffer;
#endif
    void bind(unsigned long index = 0);
};

typedef sstl::intrusive_ptr<surf_metal_texture> surf_metal_texture_ptr;

END_NAMESPACE_SURF_METAL

#endif /*USE_METAL_RENDER*/
#endif /*SURF_METAL_TEXTURE_H_INCLUDED*/
