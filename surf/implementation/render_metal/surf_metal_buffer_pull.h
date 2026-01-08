//
//  surf_gl_texture.hpp
//  West3D
//
//  Created by Andrey Naboka on 03/09/15.
//
//

#pragma once

#include <sstl/sstl_shared_ptr.h>
#include "../../surf_defs.h"

#ifdef __OBJC__
@protocol MTLBuffer;
#else
struct MTLBuffer;
#endif

NAMESPACE_SURF_METAL

class surf_metal_buffer_pull;

class surf_metal_buffer_region : public sstl::intrusive_ref_counter {
private:
    
#ifdef __OBJC__
    id<MTLBuffer>   m_buffer;
#else
    MTLBuffer*      m_buffer;
#endif
    size_t          m_offset;
    bool            m_need_allocate;
    friend          class surf_metal_buffer_pull;
    surf_metal_buffer_region(const surf_metal_buffer_region&);
    surf_metal_buffer_region& operator = (const surf_metal_buffer_region&);
public:
    enum buffer_type {
        buffer_type_vertex,
        buffer_type_fragment
    };
    
    explicit surf_metal_buffer_region( size_t size, buffer_type type, size_t align );
    ~surf_metal_buffer_region();
    
    buffer_type     type;
    size_t          size;
    size_t          align;
    
    void flush( size_t index );
    void* get_pointer();
};
typedef sstl::intrusive_ptr<surf_metal_buffer_region> surf_metal_buffer_region_ptr;

class surf_metal_buffer_pull
{
    struct buffer_item;
    size_t          m_ring_index;
    static const size_t          m_ring_size = 2;
    std::vector<buffer_item*>   m_items[m_ring_size];
    size_t    m_current_item;
    void    alloc_new_item();
    std::vector<surf_metal_buffer_region*> m_regions;
    friend class surf_metal_buffer_region;
    void allocate( surf_metal_buffer_region& region );
public:
    surf_metal_buffer_pull();
    ~surf_metal_buffer_pull();
    void begin_frame();
    void release();
};


class surf_metal_vertex_pool {
private:
    struct buffer_item;
    size_t          m_ring_index;
    static const size_t          m_ring_size = 2;
    std::vector<buffer_item*> m_items[m_ring_size];
    void    alloc_new_item();
    size_t    m_buffer_size;
    const char* m_prefix;
    size_t    m_current_item;
    size_t      m_offset;
public:
    explicit surf_metal_vertex_pool( size_t size , const char* name);
    ~surf_metal_vertex_pool();
    void begin_frame();
    void release();
    void* get_pointer();
    size_t free_size() const;
    size_t current_size() const;
    void use_data(size_t bytes);
    void alloc_new();
    
    void flush(size_t index);
};

template <class T> class surf_metal_vertex_pool_t : public surf_metal_vertex_pool {
public:
    static const size_t element_size = sizeof(T);
    explicit surf_metal_vertex_pool_t( size_t max_elements , const char* name ) : surf_metal_vertex_pool( element_size * max_elements, name ) {}
    bool has_storage( size_t elements ) const { return free_size() >= (elements*element_size); }
    T* pointer() { return static_cast<T*>(get_pointer()); }
    void mark_used( size_t elements ) { use_data(elements*element_size); }
    size_t used_elements() const { return current_size() / element_size; }
};


END_NAMESPACE_SURF_METAL
