//
//  surf_metal_buffer.h
//  West3D
//
//  Created by Andrey Naboka on 07/09/15.
//
//

#ifndef surf_metal_buffer_h
#define surf_metal_buffer_h

#include "../surf_config.h"
#ifdef USE_METAL_RENDER
#include "metal_hardware.h"
#include "surf_metal_batching.h"
#include <surf/surf_buffer.h>


NAMESPACE_SURF_METAL

static inline MTLVertexFormat convert_format( surf_vertex_declaration::component::type_t type, size_t amount ) {
    if (type == surf_vertex_declaration::component::type_byte) {
        if (amount == 2) return MTLVertexFormatUChar2;
        if (amount == 3) return MTLVertexFormatUChar3;
        if (amount == 4) return MTLVertexFormatUChar4;
    }
    if (type == surf_vertex_declaration::component::type_float) {
        if (amount == 1) return MTLVertexFormatFloat;
        if (amount == 2) return MTLVertexFormatFloat2;
        if (amount == 3) return MTLVertexFormatFloat3;
        if (amount == 4) return MTLVertexFormatFloat4;
    }
    sstl_assert(false && "unsupported vertex format");
    return MTLVertexFormatFloat;
}


class surf_metal_vbuffer : public surf_vbuffer {
public:
    id<MTLBuffer>   buffer;
    explicit surf_metal_vbuffer(size_t size, id<MTLBuffer> buffer) : surf_vbuffer(size),buffer(buffer) {}
    virtual void    set_debug_name(const char* name) override;
    ~surf_metal_vbuffer();
};

class surf_metal_ibuffer : public surf_ibuffer {
public:
    id<MTLBuffer>   buffer;
    explicit surf_metal_ibuffer(size_t size, surf_primitives_type prim_type, id<MTLBuffer> buffer) : surf_ibuffer(size,prim_type),buffer(buffer) {}
    virtual void    set_debug_name(const char* name) override;
    ~surf_metal_ibuffer();
};

class surf_metal_ubuffer : public surf_uniforms_buffer {
public:
    id<MTLBuffer>   buffer;
    explicit surf_metal_ubuffer(size_t size, id<MTLBuffer> buffer) : surf_uniforms_buffer(size),buffer(buffer) {}
    virtual void    set_debug_name(const char* name) override;
    virtual void* lock(bool readonly) override;
    virtual void unlock() override;
    ~surf_metal_ubuffer();
};


END_NAMESPACE_SURF_METAL
#endif /*USE_METAL_RENDER*/
#endif /* surf_metal_buffer_h */
