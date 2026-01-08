//
//  metal_hardware.h
//  West3D
//
//  Created by Andrey Naboka on 08/09/15.
//
//

#ifndef metal_hardware_h
#define metal_hardware_h

#include <surf/surf_defs.h>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/CADisplayLink.h>

struct batch_data
{
    MTLPrimitiveType type;
    size_t indexes_per_element;
    id<MTLBuffer>   index_buffer;
};

struct render_context {
    id<MTLCommandBuffer>            command_buffer;
    id<MTLRenderCommandEncoder>     _command_encoder;
    MTLRenderPassDescriptor*        render_pass;
    surf::surf_pixel_format format;
    surf::surf_dword   width;
    surf::surf_dword   height;
    MTLViewport        viewport;
    bool have_depth;
};

@interface metal_hadrware_impl : NSObject {
@public
    batch_data quad_batch;
    batch_data line_batch;
    batch_data triangle_batch;
    render_context  main_context;
    id<MTLCommandBuffer>            prev_command_buffer;
}

@property (nonatomic, strong) id <MTLDevice>               device;
@property (nonatomic, strong) id <MTLCommandQueue>         commandQueue;
@property (nonatomic, strong) id <MTLRenderPipelineState>  pipeline;
@property (nonatomic, strong) id <MTLBuffer>               crntIBuffer;
@property (nonatomic, strong) id <MTLDepthStencilState>    depthStencilStateWriteEnabled;
@property (nonatomic, strong) id <MTLDepthStencilState>    depthStencilStateWriteDisabled;
@property (nonatomic, strong) id <MTLDepthStencilState>    depthStencilStateDisabled;

@property (nonatomic, strong) id <CAMetalDrawable>         drawable;
@property (nonatomic, strong) id <MTLTexture>              depthTexture;

@end


#endif /* metal_hardware_h */
