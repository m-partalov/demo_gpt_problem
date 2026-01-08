//
//  surf_gl_texture.cpp
//  West3D
//
//  Created by Andrey Naboka on 03/09/15.
//
//

#include "../surf_config.h"
#if defined(USE_METAL_RENDER)

#include "surf_metal_buffer_pull.h"
#include "surf_metal_batching.h"
#import "metal_hardware.h"
#import <Metal/Metal.h>
#include "surf_metal_shader.h"

NAMESPACE_SURF_METAL

static const size_t BUFFER_SIZE = 1024*1024;

surf_metal_buffer_region::surf_metal_buffer_region( size_t size, buffer_type type , size_t align ) :  m_buffer(0),m_need_allocate(true),m_offset(0), size(size),type(type),align(align) {
    render_ctx.uniforms_buffer_pool.m_regions.push_back(this);
}

surf_metal_buffer_region::~surf_metal_buffer_region() {
    render_ctx.uniforms_buffer_pool.m_regions.erase(std::find(
                                                               render_ctx.uniforms_buffer_pool.m_regions.begin(),
                                                               render_ctx.uniforms_buffer_pool.m_regions.end(),
                                                               this));
}

void surf_metal_buffer_region::flush(size_t index) {
    if (type == buffer_type_vertex) {
        [render_ctx.encoder() setVertexBuffer:m_buffer offset:m_offset atIndex:index];
    } else {
        [render_ctx.encoder() setFragmentBuffer:m_buffer offset:m_offset atIndex:index];
    }
    m_need_allocate = true;
}

void* surf_metal_buffer_region::get_pointer() {
    if (m_need_allocate) {
        void* old_ptr = 0;
        if (m_buffer) {
            old_ptr = static_cast<char*>(m_buffer.contents) + m_offset;
        }
        render_ctx.uniforms_buffer_pool.allocate(*this);
        void* ptr = static_cast<char*>(m_buffer.contents) + m_offset;
        if (old_ptr) {
            ::memcpy(ptr, old_ptr, size);
        } else {
            ::memset(ptr, 0, size);
        }
        m_need_allocate = false;
        return ptr;
    }
    sstl_assert(m_buffer);
    return static_cast<char*>(m_buffer.contents) + m_offset;
}

struct surf_metal_buffer_pull::buffer_item {
    id<MTLBuffer>   buffer;
    size_t          size;
    size_t          used;
    size_t free() const {return size - used; }
};

surf_metal_buffer_pull::surf_metal_buffer_pull() : m_current_item(0),m_ring_index(0)
{
}

surf_metal_buffer_pull::~surf_metal_buffer_pull() {
    release();
}

void surf_metal_buffer_pull::release() {
    for (size_t r=0;r<m_ring_size;++r) {
        for (std::vector<buffer_item*>::iterator i = m_items[r].begin();i!=m_items[r].end();++i) {
            [(*i)->buffer release];
            delete *i;
        }
        m_items[r].clear();
    }
    m_current_item = 0;
}

void surf_metal_buffer_pull::begin_frame()
{
    m_ring_index = (m_ring_index + 1) % m_ring_size;
    for (std::vector<buffer_item*>::iterator i = m_items[m_ring_index].begin();i!=m_items[m_ring_index].end();++i) {
        (*i)->used = 0;
    }
    for (std::vector<surf_metal_buffer_region* >::iterator i = m_regions.begin();i!=m_regions.end();++i ) {
        (*i)->m_buffer = nil;
        (*i)->m_need_allocate = true;
    }
    m_current_item = 0;
}

void surf_metal_buffer_pull::alloc_new_item() {
    buffer_item* item = new buffer_item();
    item->buffer = [render_ctx.m_impl.device newBufferWithLength:BUFFER_SIZE options:MTLResourceOptionCPUCacheModeDefault];
    item->used = 0;
    item->size = BUFFER_SIZE;
    m_current_item = m_items[m_ring_index].size();
    item->buffer.label = [NSString stringWithFormat:@"uniforms_pool_%d",int(m_current_item)];
    m_items[m_ring_index].push_back(item);
}

static inline size_t align_offset( size_t offset , size_t align ) {
    return offset  + (align - (offset % align)) % align;
}

void surf_metal_buffer_pull::allocate(surf_metal_buffer_region& region) {
    sstl_assert(region.size < BUFFER_SIZE);
    while (m_current_item < m_items[m_ring_index].size() && (m_items[m_ring_index][m_current_item]->free()<(region.size+64) )) {
        ++m_current_item;
    }
    if (m_current_item >= m_items[m_ring_index].size()) {
        alloc_new_item();
    }
    sstl_assert(m_current_item<m_items[m_ring_index].size());
    
    region.m_buffer = m_items[m_ring_index][m_current_item]->buffer;
    region.m_offset = align_offset(m_items[m_ring_index][m_current_item]->used,region.align);
    m_items[m_ring_index][m_current_item]->used = region.m_offset + region.size;
}

struct surf_metal_vertex_pool::buffer_item {
    id<MTLBuffer>   buffer;
    size_t          used;
};

surf_metal_vertex_pool::surf_metal_vertex_pool(size_t size,const char* prefix) : m_ring_index(0),m_buffer_size(size),m_prefix(prefix),m_current_item(0),m_offset(0) {
    
}

surf_metal_vertex_pool::~surf_metal_vertex_pool() {
    release();
}

void surf_metal_vertex_pool::release() {
    for (size_t r=0;r<m_ring_size;++r) {
        for (std::vector<buffer_item*>::iterator i = m_items[r].begin();i!=m_items[r].end();++i) {
            [(*i)->buffer release];
            delete *i;
        }
        m_items[r].clear();
    }
    m_current_item = 0;
}

void surf_metal_vertex_pool::alloc_new_item() {
    buffer_item* item = new buffer_item();
    item->buffer = [render_ctx.m_impl.device newBufferWithLength:m_buffer_size options:MTLResourceOptionCPUCacheModeDefault];
    item->used = 0;
    m_current_item = m_items[m_ring_index].size();
    item->buffer.label = [NSString stringWithFormat:@"%@_pool_%d",[NSString stringWithUTF8String:m_prefix],int(m_current_item)];
    m_items[m_ring_index].push_back(item);
}

void surf_metal_vertex_pool::begin_frame() {
    m_current_item = 0;
    m_offset = 0;
    m_ring_index = (m_ring_index + 1) % m_ring_size;
    if (!m_items[m_ring_index].empty()) {
        m_items[m_ring_index][0]->used = 0;
    }
}

void* surf_metal_vertex_pool::get_pointer() {
    sstl_assert(m_current_item < m_items[m_ring_index].size());
    return static_cast<char*>(m_items[m_ring_index][m_current_item]->buffer.contents) + m_items[m_ring_index][m_current_item]->used;
}
size_t surf_metal_vertex_pool::free_size() const {
    if (m_current_item >= m_items[m_ring_index].size())
        return 0;
    return m_buffer_size - m_items[m_ring_index][m_current_item]->used;
}

size_t surf_metal_vertex_pool::current_size() const {
    if (m_current_item>=m_items[m_ring_index].size())
        return 0;
    return m_items[m_ring_index][m_current_item]->used - m_offset;
}

void surf_metal_vertex_pool::use_data(size_t bytes) {
    sstl_assert(m_current_item < m_items[m_ring_index].size());
    m_items[m_ring_index][m_current_item]->used += bytes;
    sstl_assert(m_items[m_ring_index][m_current_item]->used<=m_buffer_size);
}

void surf_metal_vertex_pool::alloc_new() {
    if (m_current_item >= m_items[m_ring_index].size()) {
        alloc_new_item();
    } else {
        ++m_current_item;
    }
    if (m_current_item >= m_items[m_ring_index].size()) {
        alloc_new_item();
    }
    m_items[m_ring_index][m_current_item]->used = 0;
    m_offset = 0;
}

void surf_metal_vertex_pool::flush(size_t index) {
    sstl_assert(m_current_item < m_items[m_ring_index].size());
    sstl_assert(m_offset < m_items[m_ring_index][m_current_item]->used);
    [render_ctx.encoder() setVertexBuffer:m_items[m_ring_index][m_current_item]->buffer offset:m_offset atIndex:index];
    m_offset = m_items[m_ring_index][m_current_item]->used;
}


END_NAMESPACE_SURF_METAL
#endif