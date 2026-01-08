//
//  surf_batching.cpp
//  West3D
//
//  Created by Andrey Naboka on 03/09/15.
//
//

#include "../surf_config.h"
#if defined(USE_METAL_RENDER)

#include "metal_hardware.h"
#include "surf_metal_buffer.h"
#include "surf_metal_texture.h"
#include "surf_metal_shader.h"


@implementation metal_hadrware_impl


-(id)init
{
    if (self = [super init]) {
        _crntIBuffer = nil;
        _device = nil;
        _commandQueue = nil;
        _pipeline = nil;
        _depthStencilStateWriteEnabled = nil;
        _depthStencilStateWriteDisabled = nil;
        _depthStencilStateDisabled = nil;
        _drawable = nil;
        
        main_context.command_buffer = nil;
        prev_command_buffer = nil;
        main_context._command_encoder = nil;
        main_context.render_pass = nil;
        
        _depthTexture = nil;
    }
    return self;
}
@end



#include "surf_metal_batching.h"
#include "surf_metal_buffer.h"
#include "surf/surf_gl.h"

#import <Metal/Metal.h>
#import <Metal/MTLTexture.h>
#import <QuartzCore/CAMetalLayer.h>
#import <Foundation/Foundation.h>
#import "metal_hardware.h"
#import <simd/simd.h>
#include "surf_metal_buffer_pull.h"
#import "metal_hardware.h"
#include "surf/surf_shader.h"
#include "surf_metal_shader.h"
#include "../lucida_console_regular_8.h"

using namespace sqc;

NAMESPACE_SURF_METAL

MTLPixelFormat convert_format( surf::surf_pixel_format fmt);

#define DUBLICATE_VERTEXES

surf_batching::surf_batching() :
    vertexes(MAX_VERTICES,"simple_vertex"),
    vertexes3d(MAX_VERTICES,"vertex3d"),
    tex2coords(MAX_VERTICES * 2,"tex2coord")
{
    m_impl = [[metal_hadrware_impl alloc] init];
    
    m_depth_test = false;
    m_write = false;
    draw_with_brush = false;
    brush_drawn = false;
    shadow_draw = false;
    primitivesAmount = 0;
    need_initialize = true;
    crnt_batch = 0;
    shadow_v_start = 0;
    crnt_texture_font = false;
    crnt_alpha_test = false;
    crnt_alpha_ref = 0.0;
    crnt_mode3d = false;
    build_shaders_required = true;
    crnt_cull_enabled = false;
    crnt_depth_enabled = false;
    crnt_depth_write_enabled = false;
    crntClipEnabled = false;
    m_texture_fill_buffer_size = 0;
    
    m_impl->line_batch.type = MTLPrimitiveTypeLine;
    m_impl->line_batch.indexes_per_element  = 2;
    m_impl->quad_batch.type = MTLPrimitiveTypeTriangle;
    m_impl->quad_batch.indexes_per_element = 3;
    m_impl->triangle_batch.type = MTLPrimitiveTypeTriangle;
    m_impl->triangle_batch.indexes_per_element = 3;
    
    m_impl->main_context.format = surf_pixel_format_rgba8;
    m_impl->main_context.have_depth = true;
    m_ctx = &m_impl->main_context;
    crnt_viewport = 0;
}

surf_batching::~surf_batching()
{
    if (m_impl)
    {
        [m_impl release];
        m_impl = nil;
    }
}

id<MTLRenderCommandEncoder> surf_batching::encoder()
{
    sstl_assert(m_ctx);
    if (!m_ctx->_command_encoder)
    {
        
        /// return nil on non-render usage, @todo, rewrite non-render usage
        if (!m_ctx->render_pass)
            return nil;
        
        sstl_assert(!m_ctx->command_buffer);
        
        m_ctx->command_buffer = [[m_impl.commandQueue commandBuffer] retain];
        m_ctx->_command_encoder = [[m_ctx->command_buffer renderCommandEncoderWithDescriptor:m_ctx->render_pass] retain];
        sstl_assert(m_ctx->_command_encoder);
        
        [m_ctx->_command_encoder setViewport:m_ctx->viewport];
        
        
        update_current_state();
    }
    return m_ctx->_command_encoder;
}

void surf_batching::update_current_state() {
    sstl_assert(m_ctx);
    [m_ctx->_command_encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    [m_ctx->_command_encoder setCullMode:crnt_cull_enabled ? MTLCullModeBack : MTLCullModeNone];
    update_depth_state();
}

id<MTLBuffer> get_new_metal_buffer(id <MTLDevice> device, const void* data, const size_t size)
{
    if (!size)
        return nil;
    
    id <MTLBuffer> new_buffer;
    if (data)
        new_buffer = [device newBufferWithBytes:data length:size options:MTLResourceOptionCPUCacheModeDefault];
    else
        new_buffer = [device newBufferWithLength:size options:MTLResourceOptionCPUCacheModeDefault];
    surf_verbose() << "[metal] allocate buffer for " << size << "b";
    return new_buffer;
}

void surf_batching::reset()
{
    need_initialize = true;
    
    for (int i = 0; i < MAX_TEXTURE_UNITS; ++i)
        crnt_texture_units[i].reset();
    
    draw_with_brush = false;
    brush_drawn = false;
    shadow_draw = false;
    primitivesAmount = 0;
    
    shadow_v_start = 0;
    crnt_texture_font = false;
    blend_enabled = true;
    crnt_alpha_test = false;
    crnt_alpha_ref = 0.0;
    crnt_mode3d = false;
    build_shaders_required = true;
    crnt_cull_enabled = false;
    crnt_depth_enabled = false;
    crnt_depth_write_enabled = false;
    crntClipEnabled = false;
    crntClipRect = surf::surf_nrect();
    crnt_viewport = 0;
    crnt_view_matrix = surf_matrix4x4::identity;
    
    ResetMatrix();
}

void surf_batching::set_render_ctx(render_context* ctx) {
    if (ctx)
    {
        m_ctx = ctx;
    }
    else
    {
        m_ctx = &m_impl->main_context;
    }
    
    if (m_ctx->_command_encoder)
    {
        update_current_state();
    }
}

void surf_batching::begin_frame(const surf::surf_nsize& screen_size,bool draw_frame)
{
    init();
    
    crnt_mode3d = false;
    
    crnt_viewport = 0;
    
    if (draw_frame)
    {
        uniforms_buffer_pool.begin_frame();
        vertexes.begin_frame();
        vertexes3d.begin_frame();
        tex2coords.begin_frame();
    }
    
    color_mask = 0xf;
    primitivesAmount = 0;
    
    if (!m_impl.drawable)
    {
        return;
    }
    
    if (draw_frame) {
        if (!m_impl.depthTexture ||
            m_impl.depthTexture.width != m_impl.drawable.texture.width ||
            m_impl.depthTexture.height != m_impl.drawable.texture.height) {
            
            MTLTextureDescriptor *textureDescriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
                                                                                                         width:m_impl.drawable.texture.width
                                                                                                        height:m_impl.drawable.texture.height
                                                                                                     mipmapped:NO];
           
            textureDescriptor.storageMode = MTLStorageModePrivate;
            textureDescriptor.usage = MTLTextureUsageRenderTarget;
            
            m_impl.depthTexture = [m_impl.device newTextureWithDescriptor:textureDescriptor];
            
        }
    }
    
    if(!m_empty_image)
    {
        m_empty_image = GenerateTexture(surf::surf_pixel_format_rgba8);
        unsigned char data[4*4*4];
        memset(data, 0xff, 4*4*4);
        m_empty_image->allocate(2, 2, data);
        m_empty_image->set_tile_flags(tile_flag_both);
    }
    
    

    if (draw_frame)
    {
        
        id<MTLTexture> framebufferTexture = m_impl.drawable.texture;
        if (!framebufferTexture)
        {
            NSLog(@"Unable to create framebuffer texture");
            return;
        }
        
        m_impl->main_context.render_pass = [MTLRenderPassDescriptor renderPassDescriptor];
        m_impl->main_context.render_pass.depthAttachment.clearDepth = 1.0f;
        m_impl->main_context.render_pass.depthAttachment.loadAction = MTLLoadActionClear;
        m_impl->main_context.render_pass.depthAttachment.storeAction = MTLStoreActionDontCare;
        m_impl->main_context.render_pass.depthAttachment.texture = m_impl.depthTexture;
        m_impl->main_context.have_depth = true;
        
        m_impl->main_context.render_pass.colorAttachments[0].texture      = framebufferTexture;
        m_impl->main_context.render_pass.colorAttachments[0].clearColor   = MTLClearColorMake(0.7, 0.7, 0.7, 1);
        m_impl->main_context.render_pass.colorAttachments[0].storeAction  = MTLStoreActionStore;
        m_impl->main_context.render_pass.colorAttachments[0].loadAction   = MTLLoadActionClear;
        m_impl->main_context.format = surf_pixel_format_rgba8;
        m_ctx = &m_impl->main_context;

        sstl_assert(m_ctx->_command_encoder == nil);
        
        [encoder() setDepthStencilState:m_impl.depthStencilStateDisabled];
        [encoder() setFrontFacingWinding:MTLWindingCounterClockwise];
        [encoder() setCullMode:MTLCullModeNone];
    }
    else
    {
        m_ctx = 0;
    }
    ResetMatrix();
    
    m_external_shader.reset();
    for (size_t i=0;i<MAX_TEXTURE_UNITS;++i) {
        crnt_texture_units[i].reset();
    }

    set_color(surf_color());
    crntClipEnabled = false;
    crntClipRect = surf_rect();
    
    draw_with_brush = false;
    brush_drawn = false;
    shadow_draw = false;
    primitivesAmount = 0;
    crnt_batch = 0;
    shadow_v_start = 0;
    crnt_texture_font = false;
    crnt_alpha_test = false;
    crnt_alpha_ref = 0.0;
    crnt_mode3d = false;
    crnt_cull_enabled = false;
    crnt_depth_enabled = false;
    crnt_depth_write_enabled = false;
    
}

void surf_batching::ResetMatrix()
{
    if (crnt_viewport) {
        crnt_view_matrix = crnt_viewport->view_matrix;
        p_matrix = crnt_viewport->projecton;
        vp_matrix = m_depth_fix_matrix * p_matrix * crnt_view_matrix;
        double y_ = m_ctx->height - crnt_viewport->rect.y - crnt_viewport->rect.cy;
        if (m_ctx) {
            m_ctx->viewport = (MTLViewport){crnt_viewport->rect.x, y_, crnt_viewport->rect.cx, crnt_viewport->rect.cy, 0.0, 1.0 };
        }
    } else {
        crnt_view_matrix = surf_matrix4x4::identity;
        
        surf::surf_rect viewport_rect;
        viewport_rect.cx = m_impl.drawable.texture.width;
        viewport_rect.cy = m_impl.drawable.texture.height;
        
        p_matrix = surf_matrix4x4::ortho(viewport_rect.x, viewport_rect.right(), viewport_rect.y, viewport_rect.top(), -1.0, 1.0);
        vp_matrix = m_depth_fix_matrix * p_matrix * crnt_view_matrix;
        if (m_ctx) {
            m_ctx->viewport = (MTLViewport){ viewport_rect.x, viewport_rect.y, viewport_rect.cx, viewport_rect.cy, 0.0, 1.0 };
        }
    }
    if (m_ctx && m_ctx->_command_encoder) {
        [m_ctx->_command_encoder setViewport:m_ctx->viewport];
    }
}

void surf_batching::end_frame(bool draw_frame)
{
    flush();
    
    sstl_assert(primitivesAmount == 0);
    
    if (draw_frame) {
        if(m_impl->main_context._command_encoder)
        {
            [m_impl->main_context._command_encoder endEncoding];
            [m_impl->main_context._command_encoder release];
            m_impl->main_context._command_encoder = nil;
        }

        if (m_impl->main_context.command_buffer && m_impl.drawable && m_impl.drawable.texture)
        {
            [m_impl->main_context.command_buffer presentDrawable:m_impl.drawable];
            [m_impl->main_context.command_buffer commit];
            m_impl.drawable = nil;
            if ( m_impl->prev_command_buffer ) {
                /// sync previous frame
                [m_impl->prev_command_buffer waitUntilCompleted];
                [m_impl->prev_command_buffer release];
                m_impl->prev_command_buffer = nil;
            }
            m_impl->prev_command_buffer = m_impl->main_context.command_buffer;
            m_impl->main_context.command_buffer = nil;
        }
        
        m_impl->main_context.render_pass = nil;
    }
    
 
    for (size_t i=0;i<MAX_TEXTURE_UNITS;++i) {
        crnt_texture_units[i].reset();
    }
    m_brush.reset();
    m_ctx = 0;
}


void surf_batching::set_ibuffer( surf_metal_ibuffer* buffer)
{
    flush();
    if (buffer) {
        m_impl.crntIBuffer = buffer->buffer;
    } else {
        m_impl.crntIBuffer = nil;
    }
}

void surf_batching::set_vbuffer( surf_metal_vbuffer* buffer)
{
    flush();
    if (buffer) {
        [encoder() setVertexBuffer:buffer->buffer offset:0 atIndex:0];
    } else {
        [encoder() setVertexBuffer:nil offset:0 atIndex:0];
    }
}


static inline bool is_mipmapped(surf::surf_gl_image_filtering f) {
    return f == surf::surf_gl_image_filtering_linear_mipmap_linear ||
        f == surf::surf_gl_image_filtering_linear_mipmap_nearest;
}

static inline bool is_linear(surf::surf_gl_image_filtering f) {
    return f != surf::surf_gl_image_filtering_nearest;
}

id <MTLSamplerState> surf_batching::get_sampler(surf::surf_draw_image_flags tile,bool mipmap,surf::surf_gl_image_filtering filtering)
{
    size_t mip_idx = (mipmap && is_mipmapped(filtering)) ? (
                                                            (filtering == surf_gl_image_filtering_linear_mipmap_linear) ? 2 : 1
    ) : 0;
    return m_samplers[mip_idx][is_linear(filtering)?1:0][(tile&tile_flag_horz)?1:0][(tile&tile_flag_vert)?1:0];
}

static id <MTLSamplerState> create_sampler(size_t mipmap,bool htile,bool vtile,bool filtered) {
    MTLSamplerDescriptor *samplerDescriptor = [[MTLSamplerDescriptor new] autorelease];
    samplerDescriptor.sAddressMode = htile ? MTLSamplerAddressModeRepeat : MTLSamplerAddressModeClampToEdge;
    samplerDescriptor.tAddressMode = vtile ? MTLSamplerAddressModeRepeat : MTLSamplerAddressModeClampToEdge;
    samplerDescriptor.minFilter  = filtered ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
    samplerDescriptor.magFilter  = filtered ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
    samplerDescriptor.mipFilter = mipmap!=0 ? ( mipmap==2 ? MTLSamplerMipFilterLinear : MTLSamplerMipFilterNearest) : MTLSamplerMipFilterNotMipmapped;
#ifdef DEBUG
    samplerDescriptor.label = [NSString stringWithFormat:@"sampler_%@%@%@%@",mipmap?@"mip":@"",htile?@"H":@"",vtile?@"V":@"",filtered?@"f":@""];
#endif
    return [render_ctx.m_impl.device newSamplerStateWithDescriptor:samplerDescriptor];
}

void surf_batching::init()
{
    if (!need_initialize)
        return;
    
    reset();
    build_shaders();
    need_initialize = false;
    
    m_depth_fix_matrix = surf::surf_matrix4x4::scale(1.0, 1.0, 0.5)  * surf::surf_matrix4x4::translate(0, 0, 1.0);
    
    {
        size_t elements_amount = MAX_VERTICES / 4 ;
        size_t bufferSize = elements_amount * 3 * 2;
        index* data = new index[bufferSize];
        size_t indx = 0;
        size_t pos = 0;
        for (size_t i = 0; i < elements_amount; ++i)
        {
            data[pos++] = indx + 0;
            data[pos++] = indx + 1;
            data[pos++] = indx + 2;
            data[pos++] = indx + 2;
            data[pos++] = indx + 1;
            data[pos++] = indx + 3;
            indx += 4;
        }
        m_impl->quad_batch.index_buffer = get_new_metal_buffer(m_impl.device,data, bufferSize * sizeof(index));
        delete [] data;
    }
    
    {
        size_t elements_amount = MAX_VERTICES / 3;
        size_t bufferSize = elements_amount * 3;
        index* data = new index[bufferSize];
        size_t indx = 0;
        size_t pos = 0;
        for (size_t i = 0; i < elements_amount; ++i)
        {
            data[pos++] = indx + 0;
            data[pos++] = indx + 1;
            data[pos++] = indx + 2;
            indx += 3;
        }
        m_impl->triangle_batch.index_buffer = get_new_metal_buffer(m_impl.device,data, bufferSize * sizeof(index));
        delete [] data;
    }
    
    {
        size_t elements_amount = MAX_VERTICES / 2;
        size_t bufferSize = elements_amount * 2;
        index* data = new index[bufferSize];
        size_t indx = 0;
        size_t pos = 0;
        for (size_t i = 0; i < elements_amount; ++i)
        {
            data[pos++] = indx + 0;
            data[pos++] = indx + 1;
            indx += 2;
        }
        m_impl->line_batch.index_buffer = get_new_metal_buffer(m_impl.device,data, bufferSize * sizeof(index));
        delete [] data;
    }
    
    {
        MTLDepthStencilDescriptor   *depthStencilDescriptor = [[MTLDepthStencilDescriptor new] autorelease];
        depthStencilDescriptor.depthCompareFunction = MTLCompareFunctionLessEqual;
        depthStencilDescriptor.depthWriteEnabled    = YES;
        m_impl.depthStencilStateWriteEnabled                       = [m_impl.device newDepthStencilStateWithDescriptor:depthStencilDescriptor];
        depthStencilDescriptor.depthWriteEnabled    = NO;
        m_impl.depthStencilStateWriteDisabled                      = [m_impl.device newDepthStencilStateWithDescriptor:depthStencilDescriptor];
        depthStencilDescriptor.depthCompareFunction = MTLCompareFunctionAlways;
        m_impl.depthStencilStateDisabled                           = [m_impl.device newDepthStencilStateWithDescriptor:depthStencilDescriptor];
    }
    
    {
        simple_vertex_descriptor = [[MTLVertexDescriptor vertexDescriptor] retain];
        simple_vertex_descriptor.attributes[0].offset = 0;
        simple_vertex_descriptor.attributes[0].format = MTLVertexFormatFloat2;
        simple_vertex_descriptor.attributes[1].offset = sizeof(float)*2;
        simple_vertex_descriptor.attributes[1].format = MTLVertexFormatFloat2;
        simple_vertex_descriptor.attributes[2].offset = sizeof(float)*(2+2);
        simple_vertex_descriptor.attributes[2].format = MTLVertexFormatFloat4;
        simple_vertex_descriptor.layouts[0].stride         = sizeof(simple_vertex);
        simple_vertex_descriptor.layouts[0].stepFunction   = MTLVertexStepFunctionPerVertex;
        
        vertex3d_descriptor = [[MTLVertexDescriptor vertexDescriptor] retain];
        vertex3d_descriptor.attributes[0].offset = 0;
        vertex3d_descriptor.attributes[0].format = MTLVertexFormatFloat3;
        vertex3d_descriptor.attributes[1].offset = sizeof(float)*3;
        vertex3d_descriptor.attributes[1].format = MTLVertexFormatFloat2;
        vertex3d_descriptor.attributes[2].offset = sizeof(float)*(2+3);
        vertex3d_descriptor.attributes[2].format = MTLVertexFormatFloat4;
        vertex3d_descriptor.layouts[0].stride         = sizeof(vertex3d);
        vertex3d_descriptor.layouts[0].stepFunction   = MTLVertexStepFunctionPerVertex;
        
        brush_vertex_descriptor = [[MTLVertexDescriptor vertexDescriptor] retain];
        brush_vertex_descriptor.attributes[0].offset = 0;
        brush_vertex_descriptor.attributes[0].format = MTLVertexFormatFloat2;
        brush_vertex_descriptor.attributes[1].offset = sizeof(float)*2;
        brush_vertex_descriptor.attributes[1].format = MTLVertexFormatFloat2;
        brush_vertex_descriptor.attributes[2].offset = sizeof(float)*(2+2);
        brush_vertex_descriptor.attributes[2].format = MTLVertexFormatFloat4;
        brush_vertex_descriptor.attributes[3].offset = 0;
        brush_vertex_descriptor.attributes[3].format = MTLVertexFormatFloat2;
        brush_vertex_descriptor.attributes[3].bufferIndex = 1;
        brush_vertex_descriptor.layouts[0].stride         = sizeof(simple_vertex);
        brush_vertex_descriptor.layouts[0].stepFunction   = MTLVertexStepFunctionPerVertex;
        brush_vertex_descriptor.layouts[1].stride         = sizeof(float)*2;
        brush_vertex_descriptor.layouts[1].stepFunction   = MTLVertexStepFunctionPerVertex;
        
        vertex3d_brush_descriptor = [[MTLVertexDescriptor vertexDescriptor] retain];
        vertex3d_brush_descriptor.attributes[0].offset = 0;
        vertex3d_brush_descriptor.attributes[0].format = MTLVertexFormatFloat3;
        vertex3d_brush_descriptor.attributes[1].offset = sizeof(float)*3;
        vertex3d_brush_descriptor.attributes[1].format = MTLVertexFormatFloat2;
        vertex3d_brush_descriptor.attributes[2].offset = sizeof(float)*(3+2);
        vertex3d_brush_descriptor.attributes[2].format = MTLVertexFormatFloat4;
        vertex3d_brush_descriptor.attributes[3].offset = 0;
        vertex3d_brush_descriptor.attributes[3].format = MTLVertexFormatFloat2;
        vertex3d_brush_descriptor.attributes[3].bufferIndex = 1;
        vertex3d_brush_descriptor.layouts[0].stride         = sizeof(vertex3d);
        vertex3d_brush_descriptor.layouts[0].stepFunction   = MTLVertexStepFunctionPerVertex;
        vertex3d_brush_descriptor.layouts[1].stride         = sizeof(float)*2;
        vertex3d_brush_descriptor.layouts[1].stepFunction   = MTLVertexStepFunctionPerVertex;
    
    }
    
    {
        size_t size = 256*4*4;
        float* fill = new float[size];
        for (size_t i=0;i<size;++i) {
            fill[i] = 0.0f;
        }
        m_empty_buffer = [m_impl.device newBufferWithBytes:fill length:size*sizeof(float) options:MTLResourceOptionCPUCacheModeDefault];
        m_empty_buffer.label = @"empty_fill_buffer";
        delete [] fill;
    }


    {
        for (size_t f=0;f<2;++f) {
            for (size_t m=0;m<3;++m) {
                for (size_t h=0;h<2;++h) {
                    for (size_t v=0;v<2;++v) {
                        m_samplers[m][f][h][v] = create_sampler(m, h, v, f);
                    }
                }
            }
        }
    }
}

const AttachementsDescriptor* surf_batching::getAttachementDescriptor(uint32_t& hash) {
    sstl_assert(m_ctx);
    union color_descr_hash {
        uint32_t all;
        struct {
            uint32_t    blend_type:2;
            uint32_t    color_mask:4;
            uint32_t    format:4;
            uint32_t    to_screen:1;
            uint32_t    depth_format:1;
        } c;
    } data;
    data.all = 0;
    data.c.blend_type = blend_enabled ? crnt_blend_type : surf_blend_disabled;
    data.c.color_mask = color_mask;
    data.c.format = m_ctx->format;
    data.c.depth_format = m_ctx->have_depth ? 1 : 0;
    data.c.to_screen = m_ctx == &m_impl->main_context ? 1 : 0;

    hash = data.all;    
    
    std::map<uint32_t,AttachementsDescriptor>::const_iterator it = m_attachement_descr.find(hash);
    if (it!=m_attachement_descr.end()) {
        return &it->second;
    }
    
    MTLRenderPipelineColorAttachmentDescriptor* colorDescriptor = [[MTLRenderPipelineColorAttachmentDescriptor alloc] init];
    colorDescriptor.pixelFormat = convert_format(m_ctx->format);
    if (m_ctx == &m_impl->main_context ) {
        data.c.to_screen = 1;
        if ( colorDescriptor.pixelFormat == MTLPixelFormatRGBA8Unorm ) {
            colorDescriptor.pixelFormat = MTLPixelFormatBGRA8Unorm;
        }
    }
    colorDescriptor.writeMask = color_mask;
    
    if(blend_enabled)
    {
        colorDescriptor.blendingEnabled = YES;
        
        colorDescriptor.rgbBlendOperation = MTLBlendOperationAdd;
        colorDescriptor.alphaBlendOperation = MTLBlendOperationAdd;
        
        switch(crnt_blend_type)
        {
            case surf_blend_alpha:
                colorDescriptor.sourceAlphaBlendFactor = MTLBlendFactorSourceAlpha;
                colorDescriptor.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
                colorDescriptor.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                colorDescriptor.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                break;
                
            case surf_blend_alpha_additive:
                colorDescriptor.sourceAlphaBlendFactor = MTLBlendFactorSourceAlpha;
                colorDescriptor.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
                colorDescriptor.destinationAlphaBlendFactor = MTLBlendFactorOne;
                colorDescriptor.destinationRGBBlendFactor = MTLBlendFactorOne;
                break;
                
            case surf_blend_multiply:
                colorDescriptor.sourceAlphaBlendFactor = MTLBlendFactorDestinationColor;
                colorDescriptor.sourceRGBBlendFactor = MTLBlendFactorDestinationColor;
                colorDescriptor.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                colorDescriptor.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                break;
                
            case surf_blend_screen:
                colorDescriptor.sourceAlphaBlendFactor = MTLBlendFactorOne;
                colorDescriptor.sourceRGBBlendFactor = MTLBlendFactorOne;
                colorDescriptor.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceColor;
                colorDescriptor.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceColor;
                break;
                
            case surf_blend_additive:
                colorDescriptor.sourceAlphaBlendFactor = MTLBlendFactorOne;
                colorDescriptor.sourceRGBBlendFactor = MTLBlendFactorOne;
                colorDescriptor.destinationAlphaBlendFactor = MTLBlendFactorOne;
                colorDescriptor.destinationRGBBlendFactor = MTLBlendFactorOne;
                break;
                
            case surf_blend_premultiplied:
            default:
                colorDescriptor.sourceAlphaBlendFactor = MTLBlendFactorOne;
                colorDescriptor.sourceRGBBlendFactor = MTLBlendFactorOne;
                colorDescriptor.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                colorDescriptor.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                break;
        }
    }
    else
    {
        colorDescriptor.blendingEnabled = NO;
    }
    AttachementsDescriptor attachement;
    attachement.color = colorDescriptor;
    attachement.depth_format = m_ctx->have_depth ? MTLPixelFormatDepth32Float : MTLPixelFormatInvalid;
    return &m_attachement_descr.insert(std::make_pair(hash, attachement)).first->second;
}

void surf_batching::finish()
{
    surf_info() << "[MTL] Finish";
    // Догнать CPU до GPU, чтобы можно было безопасно освобождать ресурсы
    flush();

    // Если вдруг остался незакрытый encoder — закрываем
    if (m_impl->main_context._command_encoder) {
        [m_impl->main_context._command_encoder endEncoding];
        [m_impl->main_context._command_encoder release];
        m_impl->main_context._command_encoder = nil;
    }

    // Если есть активный command buffer — коммитим и ждём завершения
    if (m_impl->main_context.command_buffer) {
        [m_impl->main_context.command_buffer commit];
        [m_impl->main_context.command_buffer waitUntilCompleted];
        [m_impl->main_context.command_buffer release];
        m_impl->main_context.command_buffer = nil;
    }

    // Также дожидаемся предыдущего буфера, если он ещё жив
    if (m_impl->prev_command_buffer) {
        [m_impl->prev_command_buffer waitUntilCompleted];
        [m_impl->prev_command_buffer release];
        m_impl->prev_command_buffer = nil;
    }

    // После finish() мы гарантированно синхронизированы с GPU.
}
void surf_batching::deinit()
{
    reset();
    
    if (m_impl)
    {
        if (m_impl->quad_batch.index_buffer)
        {
            [m_impl->quad_batch.index_buffer release];
            m_impl->quad_batch.index_buffer = nil;
        }
        
        if (m_impl->triangle_batch.index_buffer)
        {
            [m_impl->triangle_batch.index_buffer release];
            m_impl->triangle_batch.index_buffer = nil;
        }
        
        if (m_impl->line_batch.index_buffer)
        {
            [m_impl->line_batch.index_buffer release];
            m_impl->line_batch.index_buffer = nil;
        }
    }
    
    if (m_texture_fill_buffer)
    {
        delete [] m_texture_fill_buffer;
        m_texture_fill_buffer = 0;
    }
    
    m_texture_fill_buffer_size = 0;
    
    if (m_empty_buffer)
    {
        [m_empty_buffer release];
        m_empty_buffer = nil;
    }
    
    ReleaseTexture(debug_texture);
}

void surf_batching::SetBlendEnabled(const bool enabled)
{
    if (blend_enabled != enabled) {
        flush();
        blend_enabled = enabled;
    }
}

void surf_batching::SetBlendType(surf::surf_blend_type type)
{
    SetBlendEnabled(type != surf_blend_disabled);
    
    if (crnt_blend_type != type) {
        flush();
        crnt_blend_type = type;
    }
}

void surf_batching::SetAlphaTest(bool enabled, float alphaRef)
{
    if (enabled != crnt_alpha_test || (enabled && (crnt_alpha_ref != alphaRef)))
    {
        flush();
    }
    
    crnt_alpha_test = enabled;
    if (enabled)
    {
        crnt_alpha_ref = alphaRef;
    } else {
        crnt_alpha_ref = 0.0f;
    }
}

void surf_batching::set_clip_rect(bool enabled, const surf::surf_nrect &rect)
{
    if (enabled == crntClipEnabled && rect == crntClipRect)
        return;
    flush();
    
    crntClipEnabled = enabled;
    crntClipRect = rect;
    
    surf::surf_nrect clip_rect = surf::surf_nrect(0,0,int(m_ctx->width),
                                                  int(m_ctx->height));
    
    if (crntClipEnabled)
    {
        clip_rect.intersection_rect(surf::surf_nrect(rect.x, int(m_ctx->height)-rect.y-rect.cy, rect.cx, rect.cy ));
    } else {
        
    }
    if (clip_rect.is_empty()) {
        clip_rect.x = 0;
        clip_rect.y = 0;
        clip_rect.cx = 1;
        clip_rect.cy = 1;
    }
    MTLScissorRect scissor_rect = { NSUInteger(clip_rect.x), NSUInteger(clip_rect.y), NSUInteger(clip_rect.cx), NSUInteger(clip_rect.cy) };
    [encoder() setScissorRect:scissor_rect];
}

void surf_batching::beginShadow(const surf::surf_color &clr, const surf::surf_size &offset)
{
    SetNoBrush();
    
    if (!shadow_draw) {
        flush();
    }
    
    shadow_color = clr;
    crnt_transform.transform_notranslate(offset.cx, offset.cy, shadow_offset.cx, shadow_offset.cy);
    shadow_draw = true;
}

void surf_batching::endShadow()
{
    if (shadow_draw)
    {
        flush();
    }
    shadow_draw = false;
}

void surf_batching::begin_shadow( const surf_color& color, const surf_size& offset ) {
    beginShadow(color, offset);
}

void surf_batching::end_shadow() {
    endShadow();
}

void surf_batching::push_shadow()
{
    prevShadow = shadowInfo(shadow_draw, shadow_color, shadow_offset);
}
void surf_batching::pop_shadow()
{
    if(prevShadow.draw)
    {
        SetNoBrush();
        if (!shadow_draw) {
            flush();
        }
        
        shadow_color = prevShadow.color;
        shadow_offset = prevShadow.offset;
        shadow_draw = true;
    }
    else
    {
        if (shadow_draw) {
            flush();
        }
        shadow_draw = false;
    }
}


surf_gl_texture_ptr surf_batching::GenerateTexture( surf_pixel_format fmt )
{
 
    
    surf_gl_texture_ptr texture(new surf_metal_texture(fmt));
    
    return texture;
}

surf_metal_shader_program_ptr surf_batching::get_default_shader() {
    sstl_assert(!m_external_shader);
    
    if (crnt_texture_font) {
        return GetFont();
    }
    
    if (draw_with_brush) {
        return GetBrush(brush_mode);
    }
    
    return GetBasic();
}

surf_metal_shader_program_ptr surf_batching::GetBasic()
{
    
    surf::surf_vshader_ptr vert_shader;
    surf::surf_fshader_ptr frag_shader;
    sqc_string shader_program_name;
    
    
    if (crnt_mode3d)
    {
        shader_program_name = "vertex3d";
        vert_shader = vertex3d_shader;
    }
    else
    {
        shader_program_name = "simple_vertex";
        vert_shader = simple_vertex_shader;
    }
    
    if (crnt_texture_units[0])
    {
        if (crnt_alpha_test)
        {
            shader_program_name += "_simple_pixel_at";
            frag_shader = simple_pixel_shader_at;
        }
        else
        {
            shader_program_name += "_simple_pixel";
            frag_shader = simple_pixel_shader;
        }
    }
    else
    {
        shader_program_name += "_no_tex_pixel";
        frag_shader = no_tex_pixel_shader;
    }
    
    return GetShader(shader_program_name, vert_shader, frag_shader);
}

surf_metal_shader_program_ptr surf_batching::GetFont()
{
    
    surf::surf_vshader_ptr vert_shader = simple_vertex_shader;
    surf::surf_fshader_ptr frag_shader;
    sqc_string shader_program_name = "simple_vertex";
    
    if (crnt_alpha_test)
    {
        shader_program_name += "_font_pixel_at";
        frag_shader = font_pixel_shader_at;
    }
    else
    {
        shader_program_name += "_font_pixel";
        frag_shader = font_pixel_shader;
    }
    
    return GetShader(shader_program_name, vert_shader, frag_shader);
}

surf_metal_shader_program_ptr surf_batching::GetBrush(surf::surf_brush_mode mode)
{
    
    surf::surf_vshader_ptr vert_shader = crnt_mode3d ? brush_vertex3d_shader : brush_vertex_shader;
    surf::surf_fshader_ptr frag_shader;
    sqc_string shader_program_name = crnt_mode3d ? "brush_vertex3d" : "brush_vertex";
    
    if (crnt_alpha_test)
    {
        if (mode == surf_brush_mode_mask_alpha)
        {
            shader_program_name += "_brush_pixel_mask_alpha_at";
            frag_shader = brush_pixel_shader_mask_alpha_at;
        }
        else if (mode == surf_brush_mode_multiply)
        {
            shader_program_name += "_brush_pixel_shader_multiply_at";
            frag_shader = brush_pixel_shader_multiply_at;
        }
        else if (mode == surf_brush_mode_additive)
        {
            shader_program_name += "_brush_pixel_additive_at";
            frag_shader = brush_pixel_shader_additive_at;
        }
        else if (mode == surf_brush_mode_overlay)
        {
            shader_program_name += "_brush_pixel_overlay_at";
            frag_shader = brush_pixel_shader_overlay_at;
        }
        else if (mode == surf_brush_mode_mask_inv_alpha)
        {
            shader_program_name += "_brush_pixel_mask_alpha_inv_at";
            frag_shader = brush_pixel_shader_mask_alpha_inv_at;
        }
    }
    else
    {
        if (mode == surf_brush_mode_mask_alpha)
        {
            shader_program_name += "_brush_pixel_mask_alpha";
            frag_shader = brush_pixel_shader_mask_alpha;
        }
        else if (mode == surf_brush_mode_multiply)
        {
            shader_program_name += "_brush_pixel_shader_multiply";
            frag_shader = brush_pixel_shader_multiply;
        }
        else if (mode == surf_brush_mode_additive)
        {
            shader_program_name += "_brush_pixel_additive";
            frag_shader = brush_pixel_shader_additive;
        }
        else if (mode == surf_brush_mode_overlay)
        {
            shader_program_name += "_brush_pixel_overlay";
            frag_shader = brush_pixel_shader_overlay;
        }
        else if (mode == surf_brush_mode_mask_inv_alpha)
        {
            shader_program_name += "_brush_pixel_mask_alpha_inv";
            frag_shader = brush_pixel_shader_mask_alpha_inv;
        }
    }
    
    return GetShader(shader_program_name, vert_shader, frag_shader);
}

void surf_batching::SetShader(const surf::surf_shader_program_ptr& prg)
{
    if (m_external_shader == prg)
    {
        return;
    }
    
    flush();
    if (draw_with_brush)
    {
        SetNoBrush();
    }
    if (prg) {
        sstl_assert(sstl::dynamic_pointer_cast<surf_metal_shader_program>(prg));
        m_external_shader = sstl::static_pointer_cast<surf_metal_shader_program>(prg);
    } else {
        m_external_shader.reset();
    }
    
}

void surf_batching::SetTexture(const surf_gl_texture_ptr &texture, bool font, bool premultiplied)
{
    if (crnt_texture_units[0] != texture)
    {
        flush();
        crnt_texture_units[0] = texture;
    }
    
    if (font != crnt_texture_font)
    {
        flush();
        crnt_texture_font = font;
    }
}

void surf_batching::DrawDebugText()
{
    endShadow();
    if (!debug_texture)
    {
        debug_texture = GenerateTexture(surf_pixel_format_rgba8);
        
        if (!debug_texture)
            return;
        
        SetTexture(debug_texture, false);
        
        debug_texture->allocate(lucida_console_regular_8_width, lucida_console_regular_8_height,
                                (unsigned char*)lucida_console_regular_8_data);
    }
    SetTexture(debug_texture, false);
}

void surf_batching::flush()
{
    if (!primitivesAmount || !crnt_batch || build_shaders_required)
    {
        return;
    }
    
    if (!have_encoder())
        return;
    
    ++m_flush_counter;
    
    id<MTLRenderCommandEncoder> command_encoder = encoder();
    sstl_assert(command_encoder);
    
    
    size_t vertex_amount = 0;
    
    uint32_t vdecl_hash = 1;
    MTLVertexDescriptor* vdecl_descr = simple_vertex_descriptor;
    
    
    size_t used3d = vertexes3d.used_elements();
    auto shader = m_external_shader ? m_external_shader : get_default_shader();
    
    if (used3d)
    {
        sstl_assert(!vertexes.used_elements());
        vertex_amount =  vertexes3d.used_elements();
        vertexes3d.flush(0);
        vdecl_hash = 2;
        vdecl_descr = vertex3d_descriptor;
    }
    else
    {
        vertex_amount = vertexes.used_elements();
        sstl_assert(vertex_amount!=0);
        vertexes.flush(0);
    }
    
    if (draw_with_brush) {
        vdecl_hash |= 4;
        sstl_assert(tex2coords.used_elements() == vertex_amount*2);
        tex2coords.flush(1);
        vdecl_descr = used3d ? vertex3d_brush_descriptor : brush_vertex_descriptor;
    } else {
        sstl_assert(tex2coords.used_elements()==0);
    }
    
#ifdef DEBUG
    if (draw_with_brush) {
        if (used3d) {
            [command_encoder insertDebugSignpost:@"flush_brush_3d"];
        } else {
            [command_encoder insertDebugSignpost:@"flush_brush"];
        }
    } else {
        if (used3d) {
            [command_encoder insertDebugSignpost:@"flush_3d"];
        } else {
            [command_encoder insertDebugSignpost:@"flush"];
        }
    }
#endif

    
    const size_t index_count = primitivesAmount * crnt_batch->indexes_per_element;
    id<MTLBuffer> index_buffer = crnt_batch->index_buffer;
    
    
    
    if (crnt_alpha_test)
    {
        shader->set_uniform_float(uniform_names::alphaRef_hash, crnt_alpha_ref);
    }

    shader->set_uniform(uniform_names::viewProjectionMatrix_hash, vp_matrix);
    shader->bind(vdecl_hash, vdecl_descr);
    
    
    [command_encoder drawIndexedPrimitives:crnt_batch->type
                                indexCount:index_count
                                 indexType:MTLIndexTypeUInt16
                               indexBuffer:index_buffer
                         indexBufferOffset:0];
    
    
    shadow_v_start = 0;
    primitivesAmount = 0;
}

void surf_batching::SetBrushMode(const float* coordinates,
                                 const surf_gl_texture_ptr& tex,
                                 surf_brush_mode mode , bool npot)
{
    if (!draw_with_brush || brush_mode != mode || tex != m_brush)
    {
        flush();
    }
    
    if (!tex2coords.has_storage(8)) {
        flush();
        tex2coords.alloc_new();
    }
    
    if (tex != m_brush || !draw_with_brush)
    {
        bool need_tiling = !npot;
        if (npot)
        {
            for (size_t i = 0; i < 8; ++i)
            {
                if (coordinates[i] > 1.0f)
                {
                    need_tiling = true;
                    break;
                }
            }
        }
        
        if (need_tiling & !npot)
        {
        }
        crnt_texture_units[1] = tex;
        
        m_brush = tex;
    }
    
    brush_mode = mode;
    
    float* v = tex2coords.pointer();
    for (size_t i=0;i<8;++i) {
        *v++=coordinates[i];
    }
    
    draw_with_brush = true;
    brush_drawn = false;
}

void surf_batching::SetNoBrush()
{
    if (!draw_with_brush)
        return;
    
    flush();
    
    draw_with_brush = false;
    brush_mode = surf_brush_mode_unknown;
    m_brush = surf_gl_texture_ptr();
}

void surf_batching::SetViewport(const surf::surf_viewport* vp) {
    flush();
    this->crnt_viewport = vp;
    ResetMatrix();
}

void surf_batching::ReleaseTexture(surf_gl_texture_ptr& tex)
{
    if(tex)
    {
        tex->release_texture();
    }
}

surf_byte* surf_batching::GetTextureFillBuffer(size_t size)
{
    if (size > m_texture_fill_buffer_size)
    {
        if (m_texture_fill_buffer)
        {
            delete [] m_texture_fill_buffer;
            m_texture_fill_buffer = 0;
        }
        m_texture_fill_buffer = new surf_byte[size];
        std::fill(m_texture_fill_buffer, m_texture_fill_buffer + size, 0);
        m_texture_fill_buffer_size = size;
    }
    return m_texture_fill_buffer;
}

void surf_batching::AddQuad()
{
    primitivesAmount += 2;
}

#define COPY_COLOR vtx->color[0] = crnt_color[0];\
    vtx->color[1] = crnt_color[1];\
    vtx->color[2] = crnt_color[2];\
    vtx->color[3] = crnt_color[3]

#define VERTEX(func, i)\
    crnt_transform.func(v[i * 2], v[i * 2 + 1], vtx->x, vtx->y);\
    vtx->tx = t[i * 2];\
    vtx->ty = t[i * 2 + 1];\
    COPY_COLOR;\
    ++vtx;

void surf_batching::DrawQuad(const float *t, const float *v)
{
    endShadow();
    
    if (draw_with_brush && brush_drawn)
        SetNoBrush();
    
    begin_batch(&m_impl->quad_batch);
    if (!vertexes.has_storage(QUAD_VERTEXES)) {
        flush();
        vertexes.alloc_new();
    }
    simple_vertex* vtx = vertexes.pointer();
    
    if (!crnt_transform.is_complex())
    {
        VERTEX(transform_nc, 0)
        VERTEX(transform_nc, 1)
        VERTEX(transform_nc, 2)
        DUBLICATE_VERTEXES
        VERTEX(transform_nc, 3)
    }
    else
    {
        VERTEX(transform, 0)
        VERTEX(transform, 1)
        VERTEX(transform, 2)
        DUBLICATE_VERTEXES
        VERTEX(transform, 3)
    }
    
    if (draw_with_brush) {
        brush_drawn = true;
        tex2coords.mark_used(QUAD_VERTEXES*2);
    }
    
    vertexes.mark_used(QUAD_VERTEXES);
    
    AddQuad();
}

#undef VERTEX

void surf_batching::DrawQuad(const float* t, const float* v, const surf_image_corners_color& colors)
{
    endShadow();
    
    if (draw_with_brush && brush_drawn)
        SetNoBrush();
    
    begin_batch( &m_impl->quad_batch );
    if (!vertexes.has_storage(QUAD_VERTEXES)) {
        flush();
        vertexes.alloc_new();
    }
    
    simple_vertex* vtx = vertexes.pointer();
    
#define VERTEX(i)\
    {crnt_transform.transform(v[i * 2], v[i * 2 + 1], vtx->x, vtx->y);\
    vtx->tx = t[i * 2];\
    vtx->ty = t[i * 2 + 1];\
    const float premul = colors[i].a;\
    vtx->color[0] = colors[i].r * crnt_color[0] * premul;\
    vtx->color[1] = colors[i].g * crnt_color[1] * premul;\
    vtx->color[2] = colors[i].b * crnt_color[2] * premul;\
    vtx->color[3] = crnt_color[3] * premul;}\
    ++vtx;\

    VERTEX(0)
    VERTEX(1)
    VERTEX(2)
    DUBLICATE_VERTEXES
    VERTEX(3)
    
#undef VERTEX
    
    if (draw_with_brush) {
        brush_drawn = true;
        tex2coords.mark_used(QUAD_VERTEXES*2);
    }
    
    vertexes.mark_used(QUAD_VERTEXES);
    
    AddQuad();
}

void surf_batching::DrawQuad_nc(float x, float y, float w, float h, float tx, float ty, float tw, float th)
{
    SetNoBrush();
    begin_batch(&m_impl->quad_batch);
    
    if (!vertexes.has_storage(QUAD_VERTEXES))
    {
        if (shadow_draw && shadow_v_start)
        {
            EndDrawText();
            
            if (!vertexes.has_storage(QUAD_VERTEXES))
            {
                flush();
                vertexes.alloc_new();
            }
            
            BeginDrawText();
        }
        else
        {
            flush();
            vertexes.alloc_new();
        }
    }

    simple_vertex* vtx = vertexes.pointer();
    
    crnt_transform.transform_nc(x, y, vtx->x, vtx->y); // tl
    vtx->tx = tx;
    vtx->ty = ty + th;
    COPY_COLOR;
    ++vtx;
    crnt_transform.transform_nc(x + w, y, vtx->x, vtx->y); // tr
    vtx->tx = tx + tw;
    vtx->ty = ty + th;
    COPY_COLOR;
    ++vtx;
    crnt_transform.transform_nc(x, y + h, vtx->x, vtx->y); // bl
    vtx->tx = tx;
    vtx->ty = ty;
    COPY_COLOR;
    ++vtx;
    DUBLICATE_VERTEXES
    crnt_transform.transform_nc(x + w, y + h, vtx->x, vtx->y); // br
    vtx->tx = tx + tw;
    vtx->ty = ty;
    COPY_COLOR;
    ++vtx;
    
    vertexes.mark_used(QUAD_VERTEXES);
    AddQuad();
}

void surf_batching::DrawQuad(float x, float y, float w, float h, float tx, float ty, float tw, float th)
{
    SetNoBrush();
    begin_batch( &m_impl->quad_batch);
    
    if (!vertexes.has_storage(QUAD_VERTEXES))
    {
        if (shadow_draw && shadow_v_start)
        {
            EndDrawText();
            
            if (!vertexes.has_storage(QUAD_VERTEXES))
            {
                flush();
                vertexes.alloc_new();
            }
            
            BeginDrawText();
        }
        else
        {
            flush();
            vertexes.alloc_new();
        }
    }
    
    simple_vertex* vtx = vertexes.pointer();

    crnt_transform.transform(x, y, vtx->x, vtx->y); // tl
    vtx->tx = tx;
    vtx->ty = ty + th;
    COPY_COLOR;
    ++vtx;
    crnt_transform.transform(x + w, y, vtx->x, vtx->y); // tr
    vtx->tx = tx + tw;
    vtx->ty = ty + th;
    COPY_COLOR;
    ++vtx;
    crnt_transform.transform(x, y + h, vtx->x, vtx->y); // bl
    vtx->tx = tx;
    vtx->ty = ty;
    COPY_COLOR;
    ++vtx;
    DUBLICATE_VERTEXES
    crnt_transform.transform(x + w, y + h, vtx->x, vtx->y); // br
    vtx->tx = tx + tw;
    vtx->ty = ty;
    COPY_COLOR;
    ++vtx;
    
    vertexes.mark_used(QUAD_VERTEXES);
    AddQuad();
}

void surf_batching::BeginDrawText()
{
    shadow_v_start = shadow_draw?vertexes.pointer():0;
}

void surf_batching::EndDrawText()
{
    if (!shadow_draw)
        return;
    if (!shadow_v_start)
        return;
    size_t textVertices = vertexes.pointer() - shadow_v_start;
    if (!textVertices) {
        return;
    }
    
    simple_vertex* from = shadow_v_start;
    
    if (!vertexes.has_storage(textVertices)){
        flush();
        vertexes.alloc_new();
    }
    
    simple_vertex* to = vertexes.pointer();
    float sColor[4] = {
        shadow_color.r * shadow_color.a,
        shadow_color.g * shadow_color.a,
        shadow_color.b * shadow_color.a,
        shadow_color.a
    };
    for (size_t i = 0; i < textVertices; ++i)
    {
        *to = *from;
        from->color[0] = sColor[0];
        from->color[1] = sColor[1];
        from->color[2] = sColor[2];
        from->color[3] = sColor[3];
        from->x += shadow_offset.cx;
        from->y += shadow_offset.cy;
        ++from;
        ++to;
    }
    vertexes.mark_used(textVertices);
    primitivesAmount += (textVertices / 4) * 2;
}

void surf_batching::SetTextureUnit(const surf_gl_texture_ptr &texture, unsigned int unit)
{
    sstl_assert(unit < MAX_TEXTURE_UNITS);
    
    if (crnt_texture_units[unit] == texture)
    {
        return;
    }
    
    flush();
    crnt_texture_units[unit] = texture;
}

void surf_batching::set_color(const surf::surf_color &c)
{
    SetColor(c.r, c.g, c.b, c.a);
}

void surf_batching::push_color( ) {
    prev_color[0]=crnt_color[0];
    prev_color[1]=crnt_color[1];
    prev_color[2]=crnt_color[2];
    prev_color[3]=crnt_color[3];
}

void surf_batching::pop_color( ) {
    crnt_color[0]=prev_color[0];
    crnt_color[1]=prev_color[1];
    crnt_color[2]=prev_color[2];
    crnt_color[3]=prev_color[3];
}

void surf_batching::SetColor(float r, float g, float b, float a)
{
    if (r > 1.0)
        r = 1.0;
    if (g > 1.0)
        g = 1.0;
    if (b > 1.0)
        b = 1.0;
    if (a > 1.0)
        a = 1.0;
    
    crnt_color[0] = r * a;
    crnt_color[1] = g * a;
    crnt_color[2] = b * a;
    crnt_color[3] = a;
}

void surf_batching::clear(const surf::surf_color &clr, bool depth, float depth_val)
{
    sstl_assert(m_ctx);
    m_ctx->render_pass.colorAttachments[0].clearColor = MTLClearColorMake(clr.r, clr.g, clr.b, clr.a);
    m_ctx->render_pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    
    if (depth)
        clear_depth(depth_val);
}

void surf_batching::SetDepthState(bool test, bool write)
{
    if (crnt_depth_enabled != test ||
        (crnt_depth_enabled && write!=crnt_depth_write_enabled)) {
            flush();
    } else {
        return;
    }
    if (!test) {
        crnt_depth_enabled = false;
        crnt_depth_write_enabled= false;
    } else {
        crnt_depth_enabled = true;
        crnt_depth_write_enabled = write;
    }
    update_depth_state();
}

void surf_batching::update_depth_state() {

    if(!crnt_depth_enabled)
    {
        [encoder() setDepthStencilState:m_impl.depthStencilStateDisabled];
    }
    else
    {
        if(crnt_depth_write_enabled)
        {
            [encoder() setDepthStencilState:m_impl.depthStencilStateWriteEnabled];
        }
        else
        {
            [encoder() setDepthStencilState:m_impl.depthStencilStateWriteDisabled];
        }
    }
}

void surf_batching::clear_depth(float depth_val)
{
    sstl_assert(m_ctx);
    m_ctx->render_pass.depthAttachment.clearDepth = depth_val;
    m_ctx->render_pass.depthAttachment.loadAction = MTLLoadActionClear;
}

void surf_batching::SetCullEnabled(bool enabled)
{    
    
    
    if (crnt_cull_enabled != enabled)
    {
        flush();
        
        crnt_cull_enabled = enabled;
        
        
        if(enabled)
        {
            [encoder() setCullMode:MTLCullModeBack];
        }
        else
        {
            [encoder() setCullMode:MTLCullModeNone];
        }
    }
}
    
void surf_batching::DrawLines(const std::vector<surf_vector3>::const_iterator& begin, const std::vector<surf_vector3>::const_iterator& end)
{
    size_t amount = std::distance(begin, end);
    if (!amount)
        return;
    if (!vertexes3d.has_storage(amount)) {
        flush();
        vertexes3d.alloc_new();
    }
    
    vertex3d* vtx = vertexes3d.pointer();
    for (std::vector<surf_vector3>::const_iterator i = begin; i != end; ++i)
    {
        crnt_transform.transform(i->x, i->y, vtx->x, vtx->y);
        vtx->z = i->z;
        COPY_COLOR;
        ++vtx;
    }
    vertexes3d.mark_used(amount);
    primitivesAmount += amount / 2;
}

void surf_batching::Draw3dLines(const std::vector<surf_vector3>& points)
{
    endShadow();
    sstl_assert((points.size() & 1) == 0);
    SetNoBrush();
    
    if (vertexes.used_elements())
        flush();
    
    begin_batch(&m_impl->line_batch);
    std::vector<surf_vector3>::const_iterator begin = points.begin();
    std::vector<surf_vector3>::const_iterator end = points.end();
    while (begin != end)
    {
        size_t dist = std::distance(begin,end);
        size_t batch = dist > MAX_VERTICES ? MAX_VERTICES : dist;
        std::vector<surf_vector3>::const_iterator xend = begin;
        std::advance(xend, batch);
        this->DrawLines(begin, xend);
        begin = xend;
    }
}

void surf_batching::SetColorMask(const bool r, const bool g, const bool b, const bool a)
{
    const unsigned int mask_none  = 0;
    const unsigned int mask_red   = 0x1 << 3;
    const unsigned int mask_green = 0x1 << 2;
    const unsigned int mask_blue  = 0x1 << 1;
    const unsigned int mask_alpha = 0x1 << 0;
    const unsigned int mask_all   = 0xf;
    
    unsigned int mask = mask_none;
    if(r) mask |= mask_red;
    if(g) mask |= mask_green;
    if(b) mask |= mask_blue;
    if(a) mask |= mask_alpha;
    
    if (color_mask != mask)
        flush();
    color_mask = mask;
}


void surf_batching::DrawImage3d(const surf_vector3* positions, const surf_point* tex)
{
    endShadow();
    
    if (vertexes.used_elements())
        flush();
    
    begin_batch(&m_impl->quad_batch, true);
    if (!vertexes3d.has_storage(QUAD_VERTEXES)) {
        flush();
        vertexes3d.alloc_new();
    }
    
    vertex3d* vtx = vertexes3d.pointer();

#define VERTEX(i)\
    vtx->x = positions[i].x;\
    vtx->y = positions[i].y;\
    vtx->z = positions[i].z;\
    vtx->tx = tex[i].x;\
    vtx->ty = tex[i].y;\
    COPY_COLOR;\
    ++vtx;\

    VERTEX(0)
    VERTEX(1)
    VERTEX(2)
    DUBLICATE_VERTEXES
    VERTEX(3)

#undef VERTEX
    
    vertexes3d.mark_used(QUAD_VERTEXES);
    
    if (draw_with_brush) {
        brush_drawn = true;
        tex2coords.mark_used(QUAD_VERTEXES*2);
    }
    
    AddQuad();
}

void surf_batching::DrawRect(const surf_point& pos, const surf_size& size, const surf_color& clr)
{
    endShadow();
    SetNoBrush();

    begin_batch(&m_impl->line_batch);
    if (!vertexes.has_storage(4*2)) {
        flush();
        vertexes.alloc_new();
    }
    
    simple_vertex* vtx = vertexes.pointer();
    surf_point pts[] = {
        pos,
        pos + surf_point(size.cx, 0),
        pos + surf_point(size.cx, size.cy),
        pos + surf_point(0, size.cy)
    };
    float crnt_color[] = {
        clr.r * clr.a,
        clr.g * clr.a,
        clr.b * clr.a,
        clr.a
    };
    static size_t indices_v[] = {0, 1, 1, 2, 2, 3, 3, 0};
    for (size_t i = 0; i < sizeof(indices_v) / sizeof(indices_v[0]); ++i)
    {
        crnt_transform.transform(pts[indices_v[i]].x, pts[indices_v[i]].y, vtx->x, vtx->y);
        COPY_COLOR;
        ++vtx;
    }
    vertexes.mark_used(4*2);
    primitivesAmount += 4;
}

size_t surf_batching::GetMaxTextureUnits()
{
    return MAX_TEXTURE_UNITS;
}


void surf_batching::begin_batch(batch_data* pr, bool mode3d)
{
    if (crnt_batch == pr && crnt_mode3d == mode3d)
        return;
    
    flush();
    crnt_batch = pr;
    crnt_mode3d = mode3d;
}

void surf_batching::begin_draw_lines(bool mode3d) {
    begin_batch(&m_impl->line_batch,mode3d);
    SetTexture(surf_gl_texture_ptr(),false);
}

void surf_batching::build_shaders()
{
    if (!build_shaders_required)
        return;
    
    build_shaders_required = false;
    
    simple_vertex_shader.reset(new surf_metal_vshader());
    simple_vertex_shader->set_source("#include <metal_stdlib>\n"
                                     "#include <metal_matrix>\n"
                                     "#include <simd/simd.h>\n"
                                     "using namespace metal;\n"
                                     "struct Vertex\n"
                                     "{\n"
                                     "    float2 vPosition [[attribute(0)]];\n"
                                     "    float2 tPosition [[attribute(1)]];\n"
                                     "    float4 vColor [[attribute(2)]];\n"
                                     "};\n"
                                     "struct ProjectedVertex\n"
                                     "{\n"
                                     "    float4 position [[position]];\n"
                                     "    float4 color;\n"
                                     "    float2 tCoords;\n"
                                     "};\n"
                                     "typedef struct\n"
                                     "{\n"
                                     "    simd::float4x4 viewProjectionMatrix;\n"
                                     "} UniformsMatrixes;\n"
                                     "vertex ProjectedVertex vertex_main(Vertex vert [[stage_in]], constant UniformsMatrixes &uniforms [[buffer(1)]])\n"
                                     "{\n"
                                     "    ProjectedVertex outVert;\n"
                                     "    outVert.position = uniforms.viewProjectionMatrix * float4(vert.vPosition, 0.0, 1.0);\n"
                                     "    outVert.tCoords = vert.tPosition;\n"
                                     "    outVert.color = vert.vColor;\n"
                                     "    return outVert;\n"
                                     "}\n");
    
    vertex3d_shader.reset(new surf_metal_vshader());
    vertex3d_shader->set_source("#include <metal_stdlib>\n"
                                "#include <metal_matrix>\n"
                                "#include <simd/simd.h>\n"
                                "using namespace metal;\n"
                                "struct Vertex\n"
                                "{\n"
                                "    float3 vPosition [[attribute(0)]];\n"
                                "    float2 tPosition [[attribute(1)]];\n"
                                "    float4 vColor [[attribute(2)]];\n"
                                "};\n"
                                "struct ProjectedVertex\n"
                                "{\n"
                                "    float4 position [[position]];\n"
                                "    float4 color;\n"
                                "    float2 tCoords;\n"
                                "};\n"
                                "typedef struct\n"
                                "{\n"
                                "    simd::float4x4 viewProjectionMatrix;\n"
                                "} UniformsMatrixes;\n"
                                "vertex ProjectedVertex vertex_main(Vertex vert [[stage_in]], constant UniformsMatrixes &uniforms [[buffer(1)]])\n"
                                "{\n"
                                "    ProjectedVertex outVert;\n"
                                "    outVert.position = uniforms.viewProjectionMatrix * float4(vert.vPosition, 1.0);\n"
                                "    outVert.tCoords = vert.tPosition;\n"
                                "    outVert.color = vert.vColor;\n"
                                "    return outVert;\n"
                                "}\n");

    brush_vertex_shader.reset(new surf_metal_vshader);
    brush_vertex_shader->set_source("#include <metal_stdlib>\n"
                                    "#include <metal_matrix>\n"
                                    "#include <simd/simd.h>\n"
                                    "using namespace metal;\n"
                                    "struct Vertex\n"
                                    "{\n"
                                    "    float2 vPosition [[attribute(0)]];\n"
                                    "    float2 tPosition [[attribute(1)]];\n"
                                    "    float4 vColor [[attribute(2)]];\n"
                                    "    float2 tPosition1 [[attribute(3)]];\n"
                                    "};\n"
                                    "struct ProjectedVertex\n"
                                    "{\n"
                                    "    float4 position [[position]];\n"
                                    "    float4 color;\n"
                                    "    float2 tCoords;\n"
                                    "    float2 tCoords1;\n"
                                    "};\n"
                                    "typedef struct\n"
                                    "{\n"
                                    "    simd::float4x4 viewProjectionMatrix;\n"
                                    "} UniformsMatrixes;\n"
                                    "vertex ProjectedVertex vertex_main(Vertex vert [[stage_in]], constant UniformsMatrixes &uniforms [[buffer(2)]])\n"
                                    "{\n"
                                    "    ProjectedVertex outVert;\n"
                                    "    outVert.position = uniforms.viewProjectionMatrix * float4(vert.vPosition, 0.0, 1.0);\n"
                                    "    outVert.tCoords = vert.tPosition;\n"
                                    "    outVert.tCoords1 = vert.tPosition1;\n"
                                    "    outVert.color = vert.vColor;\n"
                                    "    return outVert;\n"
                                    "}\n");
    
    brush_vertex3d_shader.reset(new surf_metal_vshader);
    brush_vertex3d_shader->set_source("#include <metal_stdlib>\n"
                                    "#include <metal_matrix>\n"
                                    "#include <simd/simd.h>\n"
                                    "using namespace metal;\n"
                                    "struct Vertex\n"
                                    "{\n"
                                    "    float3 vPosition [[attribute(0)]];\n"
                                    "    float2 tPosition [[attribute(1)]];\n"
                                    "    float4 vColor [[attribute(2)]];\n"
                                    "    float2 tPosition1 [[attribute(3)]];\n"
                                    "};\n"
                                    "struct ProjectedVertex\n"
                                    "{\n"
                                    "    float4 position [[position]];\n"
                                    "    float4 color;\n"
                                    "    float2 tCoords;\n"
                                    "    float2 tCoords1;\n"
                                    "};\n"
                                    "typedef struct\n"
                                    "{\n"
                                    "    simd::float4x4 viewProjectionMatrix;\n"
                                    "} UniformsMatrixes;\n"
                                    "vertex ProjectedVertex vertex_main(Vertex vert [[stage_in]], constant UniformsMatrixes &uniforms [[buffer(2)]])\n"
                                    "{\n"
                                    "    ProjectedVertex outVert;\n"
                                    "    outVert.position = uniforms.viewProjectionMatrix * float4(vert.vPosition, 1.0);\n"
                                    "    outVert.tCoords = vert.tPosition;\n"
                                    "    outVert.tCoords1 = vert.tPosition1;\n"
                                    "    outVert.color = vert.vColor;\n"
                                    "    return outVert;\n"
                                    "}\n");
    
    simple_pixel_shader.reset(new surf_metal_fshader());
    simple_pixel_shader->set_source("#include <metal_stdlib>\n"
                                    "#include <metal_matrix>\n"
                                    "#include <simd/simd.h>\n"
                                    "using namespace metal;\n"
                                    "struct ProjectedVertex\n"
                                    "{\n"
                                    "    float4 position [[position]];\n"
                                    "    float4 color;\n"
                                    "    float2 tCoords;\n"
                                    "};\n"
                                    "typedef struct\n"
                                    "{\n"
                                    "    simd::float4x4 viewProjectionMatrix;\n"
                                    "} UniformsMatrixes;\n"
                                    "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], texture2d<float> tex0 [[texture(0)]], sampler tDiffuse [[sampler(0)]])\n"
                                    "{\n"
                                    "    return vert.color * tex0.sample(tDiffuse, vert.tCoords);\n"
                                    "}\n");
    
    simple_pixel_shader_at.reset(new surf_metal_fshader());
    simple_pixel_shader_at->set_source("#include <metal_stdlib>\n"
                                       "#include <metal_matrix>\n"
                                       "#include <simd/simd.h>\n"
                                       "using namespace metal;\n"
                                       "struct ProjectedVertex\n"
                                       "{\n"
                                       "    float4 position [[position]];\n"
                                       "    float4 color;\n"
                                       "    float2 tCoords;\n"
                                       "};\n"
                                       "typedef struct"
                                       "{\n"
                                       "    float mAlphaCheck;\n"
                                       "} Uniforms;\n"
                                       "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], constant Uniforms &uniforms [[buffer(0)]],\n"
                                       "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse [[sampler(0)]])\n"
                                       "{\n"
                                       "    float4 res = vert.color * tex0.sample(tDiffuse, vert.tCoords);\n"
                                       "    if (res.a < uniforms.mAlphaCheck) discard_fragment();\n"
                                       "    return res;\n"
                                        "}\n");
    
    no_tex_pixel_shader.reset(new surf_metal_fshader());
    no_tex_pixel_shader->set_source("#include <metal_stdlib>\n"
                                    "#include <metal_matrix>\n"
                                    "#include <simd/simd.h>\n"
                                    "using namespace metal;\n"
                                    "struct ProjectedVertex\n"
                                    "{\n"
                                    "    float4 position [[position]];\n"
                                    "    float4 color;\n"
                                    "    float2 tCoords;\n"
                                    "};\n"
                                    "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]])\n"
                                    "{\n"
                                    "    return vert.color;\n"
                                    "}\n");
    
    brush_pixel_shader_additive.reset(new surf_metal_fshader());
    brush_pixel_shader_additive->set_source("#include <metal_stdlib>\n"
                                            "#include <metal_matrix>\n"
                                            "#include <simd/simd.h>\n"
                                            "using namespace metal;\n"
                                            "struct ProjectedVertex\n"
                                            "{\n"
                                            "    float4 position [[position]];\n"
                                            "    float4 color;\n"
                                            "    float2 tCoords;\n"
                                            "    float2 tCoords1;\n"
                                            "};\n"
                                            "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]],\n"
                                            "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                            "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                            "{\n"
                                            "    float4 c0 = tex0.sample(tDiffuse0, vert.tCoords);\n"
                                            "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                            "    return vert.color * float4(c0.r + c1.r, c0.g + c1.g, c0.b + c1.b, c0.a);\n"
                                            "}\n");
    
    brush_pixel_shader_additive_at.reset(new surf_metal_fshader());
    brush_pixel_shader_additive_at->set_source("#include <metal_stdlib>\n"
                                                "#include <metal_matrix>\n"
                                                "#include <simd/simd.h>\n"
                                                "using namespace metal;\n"
                                                "struct ProjectedVertex\n"
                                                "{\n"
                                                "    float4 position [[position]];\n"
                                                "    float4 color;\n"
                                                "    float2 tCoords;\n"
                                                "    float2 tCoords1;\n"
                                                "};\n"
                                                "typedef struct"
                                                "{\n"
                                                "    float mAlphaCheck;\n"
                                                "} Uniforms;\n"
                                                "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], constant Uniforms &uniforms [[buffer(0)]],\n"
                                                "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                                "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                                "{\n"
                                                "    float4 c0 = tex0.sample(tDiffuse0, vert.tCoords);\n"
                                                "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                                "    float4 res = vert.color * float4(c0.r + c1.r, c0.g + c1.g, c0.b + c1.b, c0.a);\n"
                                                "    if (res.a < uniforms.mAlphaCheck) discard_fragment();\n"
                                                "    return res;\n"
                                                "}\n");
    
    brush_pixel_shader_mask_alpha.reset(new surf_metal_fshader());
    brush_pixel_shader_mask_alpha->set_source("#include <metal_stdlib>\n"
                                              "#include <metal_matrix>\n"
                                              "#include <simd/simd.h>\n"
                                              "using namespace metal;\n"
                                              "struct ProjectedVertex\n"
                                              "{\n"
                                              "    float4 position [[position]];\n"
                                              "    float4 color;\n"
                                              "    float2 tCoords;\n"
                                              "    float2 tCoords1;\n"
                                              "};\n"
                                              "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]],\n"
                                              "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                              "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                              "{\n"
                                              "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                              "    float a = tex0.sample(tDiffuse0, vert.tCoords).a;\n"
                                              "    return vert.color * float4(c1.r * a, c1.g * a, c1.b * a, c1.a * a);\n"
                                              "}\n");
    
    brush_pixel_shader_mask_alpha_at.reset(new surf_metal_fshader());
    brush_pixel_shader_mask_alpha_at->set_source("#include <metal_stdlib>\n"
                                                 "#include <metal_matrix>\n"
                                                 "#include <simd/simd.h>\n"
                                                 "using namespace metal;\n"
                                                 "struct ProjectedVertex\n"
                                                 "{\n"
                                                 "    float4 position [[position]];\n"
                                                 "    float4 color;\n"
                                                 "    float2 tCoords;\n"
                                                 "    float2 tCoords1;\n"
                                                 "};\n"
                                                 "typedef struct"
                                                 "{\n"
                                                 "    float mAlphaCheck;\n"
                                                 "} Uniforms;\n"
                                                 "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], constant Uniforms &uniforms [[buffer(0)]],\n"
                                                 "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                                 "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                                 "{\n"
                                                 "    float4 c1 = tex0.sample(tDiffuse1, vert.tCoords1);\n"
                                                 "    float a = tex1.sample(tDiffuse0, vert.tCoords).a;\n"
                                                 "    float4 res = vert.color * float4(c1.r * a, c1.g * a, c1.b * a, c1.a * a);\n"
                                                 "    if (res.a < uniforms.mAlphaCheck) discard_fragment();\n"
                                                 "    return res;\n"
                                                 "}\n");
    
    brush_pixel_shader_mask_alpha_inv.reset(new surf_metal_fshader());
    brush_pixel_shader_mask_alpha_inv->set_source("#include <metal_stdlib>\n"
                                                  "#include <metal_matrix>\n"
                                                  "#include <simd/simd.h>\n"
                                                  "using namespace metal;\n"
                                                  "struct ProjectedVertex\n"
                                                  "{\n"
                                                  "    float4 position [[position]];\n"
                                                  "    float4 color;\n"
                                                  "    float2 tCoords;\n"
                                                  "    float2 tCoords1;\n"
                                                  "};\n"
                                                  "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]],\n"
                                                  "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                                  "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                                  "{\n"
                                                  "    float4 c0 = vert.color * tex0.sample(tDiffuse0, vert.tCoords);\n"
                                                  "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                                  "    return c1 * (1.0 - c0.a);\n"
                                                  "}\n");
    
    brush_pixel_shader_mask_alpha_inv_at.reset(new surf_metal_fshader());
    brush_pixel_shader_mask_alpha_inv_at->set_source("#include <metal_stdlib>\n"
                                                     "#include <metal_matrix>\n"
                                                     "#include <simd/simd.h>\n"
                                                     "using namespace metal;\n"
                                                     "struct ProjectedVertex\n"
                                                     "{\n"
                                                     "    float4 position [[position]];\n"
                                                     "    float4 color;\n"
                                                     "    float2 tCoords;\n"
                                                     "    float2 tCoords1;\n"
                                                     "};\n"
                                                     "typedef struct"
                                                     "{\n"
                                                     "    float mAlphaCheck;\n"
                                                     "} Uniforms;\n"
                                                     "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], constant Uniforms &uniforms [[buffer(0)]],\n"
                                                     "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                                     "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                                     "{\n"
                                                     "    float4 c0 = vert.color * tex0.sample(tDiffuse0, vert.tCoords);\n"
                                                     "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                                     "    float4 res = c1 * (1.0 - c0.a);\n"
                                                     "    if (res.a < uniforms.mAlphaCheck) discard_fragment();\n"
                                                     "    return res;\n"
                                                     "}\n");
    
    brush_pixel_shader_multiply.reset(new surf_metal_fshader());
    brush_pixel_shader_multiply->set_source("#include <metal_stdlib>\n"
                                            "#include <metal_matrix>\n"
                                            "#include <simd/simd.h>\n"
                                            "using namespace metal;\n"
                                            "struct ProjectedVertex\n"
                                            "{\n"
                                            "    float4 position [[position]];\n"
                                            "    float4 color;\n"
                                            "    float2 tCoords;\n"
                                            "    float2 tCoords1;\n"
                                            "};\n"
                                            "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]],\n"
                                            "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                            "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                            "{\n"
                                            "    float4 c0 = tex0.sample(tDiffuse0, vert.tCoords);\n"
                                            "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                            "    return vert.color * float4(c0.r * c1.r, c0.g * c1.g, c0.b * c1.b, c0.a * c1.a);\n"
                                            "}\n");
    
    brush_pixel_shader_multiply_at.reset(new surf_metal_fshader());
    brush_pixel_shader_multiply_at->set_source("#include <metal_stdlib>\n"
                                               "#include <metal_matrix>\n"
                                               "#include <simd/simd.h>\n"
                                               "using namespace metal;\n"
                                               "struct ProjectedVertex\n"
                                               "{\n"
                                               "    float4 position [[position]];\n"
                                               "    float4 color;\n"
                                               "    float2 tCoords;\n"
                                               "    float2 tCoords1;\n"
                                               "};\n"
                                               "typedef struct"
                                               "{\n"
                                               "    float mAlphaCheck;\n"
                                               "} Uniforms;\n"
                                               "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], constant Uniforms &uniforms [[buffer(0)]],\n"
                                               "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                               "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                               "{\n"
                                               "    float4 c0 = tex0.sample(tDiffuse0, vert.tCoords);\n"
                                               "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                               "    float4 res = vert.color * float4(c0.r * c1.r, c0.g * c1.g, c0.b * c1.b, c0.a * c1.a);\n"
                                               "    if (res.a < uniforms.mAlphaCheck) discard_fragment();\n"
                                               "    return res;\n"
                                               "}\n");

    brush_pixel_shader_overlay.reset(new surf_metal_fshader());
    brush_pixel_shader_overlay->set_source("#include <metal_stdlib>\n"
                                           "#include <metal_matrix>\n"
                                           "#include <simd/simd.h>\n"
                                           "using namespace metal;\n"
                                            "struct ProjectedVertex\n"
                                            "{\n"
                                            "    float4 position [[position]];\n"
                                            "    float4 color;\n"
                                            "    float2 tCoords;\n"
                                            "    float2 tCoords1;\n"
                                            "};\n"
                                            "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]],\n"
                                            "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                            "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                            "{\n"
                                            "    float4 c0 = vert.color * tex0.sample(tDiffuse1, vert.tCoords);\n"
                                            "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                            "    return float4(c0.r * c1.r, c0.g * c1.g, c0.b * c1.b, c1.a);\n"
                                            "}\n");
    
    brush_pixel_shader_overlay_at.reset(new surf_metal_fshader());
    brush_pixel_shader_overlay_at->set_source("#include <metal_stdlib>\n"
                                              "#include <metal_matrix>\n"
                                              "#include <simd/simd.h>\n"
                                              "using namespace metal;\n"
                                              "struct ProjectedVertex\n"
                                              "{\n"
                                              "    float4 position [[position]];\n"
                                              "    float4 color;\n"
                                              "    float2 tCoords;\n"
                                              "    float2 tCoords1;\n"
                                              "};\n"
                                              "typedef struct"
                                              "{\n"
                                              "    float mAlphaCheck;\n"
                                              "} Uniforms;\n"
                                              "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], constant Uniforms &uniforms [[buffer(0)]],\n"
                                              "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse0 [[sampler(0)]],\n"
                                              "                              texture2d<float> tex1 [[texture(1)]], sampler tDiffuse1 [[sampler(1)]])\n"
                                              "{\n"
                                              "    float4 c0 = vert.color * tex0.sample(tDiffuse0, vert.tCoords);\n"
                                              "    float4 c1 = tex1.sample(tDiffuse1, vert.tCoords1);\n"
                                              "    float4 res = float4(c0.r * c1.r, c0.g * c1.g, c0.b * c1.b, c1.a);\n"
                                              "    if (res.a < uniforms.mAlphaCheck) discard_fragment();\n"
                                              "    return res;\n"
                                              "}\n");
    
    font_pixel_shader.reset(new surf_metal_fshader());
    font_pixel_shader->set_source("#include <metal_stdlib>\n"
                                  "#include <metal_matrix>\n"
                                  "#include <simd/simd.h>\n"
                                  "using namespace metal;\n"
                                  "struct ProjectedVertex\n"
                                  "{\n"
                                  "    float4 position [[position]];\n"
                                  "    float4 color;\n"
                                  "    float2 tCoords;\n"
                                  "};\n"
                                  "typedef struct\n"
                                  "{\n"
                                  "    simd::float4x4 viewProjectionMatrix;\n"
                                  "} UniformsMatrixes;\n"
                                  "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], texture2d<float> tex0 [[texture(0)]], sampler tDiffuse [[sampler(0)]])\n"
                                  "{\n"
                                  "    return vert.color * tex0.sample(tDiffuse, vert.tCoords).a;\n"
                                  "}\n");
    
    font_pixel_shader_at.reset(new surf_metal_fshader());
    font_pixel_shader_at->set_source("#include <metal_stdlib>\n"
                                     "#include <metal_matrix>\n"
                                     "#include <simd/simd.h>\n"
                                     "using namespace metal;\n"
                                     "struct ProjectedVertex\n"
                                     "{\n"
                                     "    float4 position [[position]];\n"
                                     "    float4 color;\n"
                                     "    float2 tCoords;\n"
                                     "};\n"
                                     "typedef struct"
                                     "{\n"
                                     "    float mAlphaCheck;\n"
                                     "} Uniforms;\n"
                                     "fragment float4 fragment_main(ProjectedVertex vert [[stage_in]], constant Uniforms &uniforms [[buffer(0)]],\n"
                                     "                              texture2d<float> tex0 [[texture(0)]], sampler tDiffuse [[sampler(0)]])\n"
                                     "{\n"
                                     "    float4 res = vert.color * tex0.sample(tDiffuse, vert.tCoords).r;\n"
                                     "    if (res.a < uniforms.mAlphaCheck) discard_fragment();\n"
                                     "    return res;\n"
                                     "}\n");
}

surf_metal_shader_program_ptr surf_batching::GetShader(const sqc::sqc_string& name, surf::surf_vshader_ptr vert_shader, surf::surf_fshader_ptr frag_shader)
{
    shader_program_map::const_iterator it = shader_programs.find(name);
    if (it != shader_programs.end())
    {
        return it->second;
    }
    
    if (!vert_shader || !frag_shader)
        return surf_metal_shader_program_ptr();
    
    surf_metal_shader_program_ptr shader_program(new surf_metal_shader_program(name));
    shader_program->set_shader(vert_shader);
    shader_program->set_shader(frag_shader);
    if (!shader_program->link()) {
        sstl_assert(false);
    }
    
    if (vert_shader == brush_vertex_shader) {
        shader_program->active_set_texture_slot("tex0", 0);
        shader_program->active_set_texture_slot("tex1", 1);
    } else {
        shader_program->active_set_texture_slot("tex0", 0);
    }
    
    shader_programs[name] = shader_program;
    
    return shader_program;
}


void surf_batching::begin_marked_group( const char* name ) {
    [encoder() pushDebugGroup:[NSString stringWithUTF8String:name]];
}
void surf_batching::end_marked_group(const char*) {
    [encoder() popDebugGroup];
}

void surf_batching::draw_triangles( const surf_texture_ptr& texture, const surf_image_point* points, size_t amount ) {

    const surf_nsize& texture_raw_size = texture ? texture->get_size() : surf_nsize(1, 1);
    
    surf_val iw = 1.0f / texture_raw_size.cx;
    surf_val ih = 1.0f / texture_raw_size.cy;
    const surf_image_point* pnt = points;
    
    endShadow();
    if (draw_with_brush && brush_drawn) SetNoBrush();
    begin_batch(&m_impl->triangle_batch);
    
    if (!vertexes.has_storage(amount)) {
        flush();
        vertexes.alloc_new();
    }
    simple_vertex* vtx = vertexes.pointer();
    
    sstl_assert(amount<MAX_VERTICES);
    sstl_assert((amount%3)==0);
    
    
    for (size_t i=0;i<amount;++i) {
        
        crnt_transform.transform(pnt->dst.x,pnt->dst.y,vtx->x,vtx->y);
        vtx->tx = pnt->src.x * iw;
        vtx->ty = pnt->src.y * ih;
        
        const float premul = pnt->color.a;
        vtx->color[0]=pnt->color.r*crnt_color[0]*premul;
        vtx->color[1]=pnt->color.g*crnt_color[1]*premul;
        vtx->color[2]=pnt->color.b*crnt_color[2]*premul;
        vtx->color[3]=crnt_color[3]*premul;
        
        ++pnt;
        ++vtx;
    }
    vertexes.mark_used(amount);
    
    primitivesAmount += amount / 3;
}

surf_texture_ptr surf_batching::create_texture(surf_pixel_format fmt) {
    return GenerateTexture(fmt);
}

void surf_batching::release_texture( surf_texture_ptr& texture ) {
    texture.reset();
}

void surf_batching::set_texture( const surf_texture_ptr& texture, bool is_font , bool premultiplied  ){
    surf_metal_texture_ptr tex;
    if (texture) {
        tex = sstl::static_pointer_cast<surf_metal_texture>(texture);
    }
    SetTexture(tex, is_font, premultiplied);
}
void surf_batching::set_texture_unit( const surf_texture_ptr& texture, unsigned int slot ){
    surf_metal_texture_ptr tex;
    if (texture) {
        tex = sstl::static_pointer_cast<surf_metal_texture>(texture);
    }
    SetTextureUnit(tex, slot);
}

void surf_batching::set_brush_mode(const float* coordinates, const surf_texture_ptr& tex, surf_brush_mode mode ) {
    surf_metal_texture_ptr t;
    if (tex) {
        t = sstl::static_pointer_cast<surf_metal_texture>(tex);
    }
    SetBrushMode(coordinates, t, mode, tex ? tex->is_npot() : false);
}

surf_shader_program_ptr surf_batching::get_shader() const {
    return m_external_shader;
}

bool    surf_batching::get_last_graphics_error(surf_string& error_msg) {
    return false;
}
bool    surf_batching::get_first_graphics_error(surf_string& error_msg) {
    return false;
}


END_NAMESPACE_SURF_METAL

#endif
