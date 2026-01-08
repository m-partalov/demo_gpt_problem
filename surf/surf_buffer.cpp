//
//  surf_buffer.cpp
//  West3D
//
//  Created by Andrey Kunitsyn on 4/1/13.
//
//

#include "surf_buffer.h"
#include "surf_gl.h"
#include "sstl/sstl_hash.h"


NAMESPACE_SURF

surf_buffer::surf_buffer(size_t size) : m_size(size) {
    
}



surf_buffer::~surf_buffer() {
}

surf_ibuffer::surf_ibuffer(size_t size, surf_primitives_type type ) : surf_buffer(size), m_primitives_type(type) {
    
}

size_t  surf_ibuffer::indexes_amount() const {
    return get_memory_usage() / sizeof(short);
}

size_t  surf_ibuffer::triangles_amount() const {
    return (m_primitives_type == surf_primitives_type_triangles_strip) ?
                (indexes_amount() - 2) : indexes_amount() / 3;
}

surf_vbuffer::surf_vbuffer( size_t size ) : surf_buffer(size) {
    m_decl.start_bone = 0;
    m_decl.count_bones = 0;
}

surf_uniforms_buffer::surf_uniforms_buffer(size_t size) : surf_buffer(size) {
    
}



void    surf_vbuffer::set_vertex_size( size_t size ) {
    m_decl.vsize = size;
}

void    surf_vbuffer::add_vertex_component( const char* name, size_t offset, surf_vertex_declaration::component::type_t type, size_t amount ) {
   m_decl.add_component(name,offset,type,amount);
}

SSTL_BEGIN_BASIC_OBJECT(surf_vertex_declaration)
SSTL_PROPERTY_RO("vertex_size",get_vertex_size)
SSTL_PROPERTY_RO("start_bone",get_start_bone)
SSTL_PROPERTY_RO("count_bones",get_count_bones)
SSTL_PROPERTY_RO("bones_per_vertex",get_bones_per_vertex)
SSTL_END_OBJECT()

SSTL_BEGIN_BASIC_OBJECT(surf_vertex_declaration::component)
SSTL_PROPERTY_RO("amount",get_amount)
SSTL_PROPERTY_RO("offset",get_offset)
SSTL_PROPERTY_RO("type_name",get_type_name)
SSTL_PROPERTY_RO("name_hash",get_name_hash)
SSTL_END_OBJECT()
surf::surf_string surf_vertex_declaration::component::get_type_name() const{
    switch (type)
    {
        case type_float: return "float"; break;
        case type_byte: return "byte"; break;
        default: assert(false && "unknown type");
    }
	return "unknown";
}
void surf_vertex_declaration::add_component(const char *name, size_t offset, surf_vertex_declaration::component::type_t type, size_t amount)
{
    surf_vertex_declaration::component comp;
    comp.offset = offset;
    comp.amount = amount;
    comp.type = type;
    comp.name_hash = sstl::djb2_hash(name);
    components[name]=comp;
}

END_NAMESPACE_SURF

