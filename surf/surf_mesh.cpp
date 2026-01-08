//
//  surf_mesh.cpp
//  West3D
//
//  Created by Andrey Kunitsyn on 4/2/13.
//
//

#include "surf_mesh.h"
#include "surf_gl.h"
#include "surf_buffer.h"
#include "surf_shader.h"
#include "surf_matrix4.h"



NAMESPACE_SURF
surf_mesh::surf_mesh(const surf_string& name) : m_name( name ),
    m_auto_orientation(mesh_auto_orientation_none) {
    
}

surf_mesh::~surf_mesh() {
    
}

bool    surf_mesh::is_valid() const {
    return m_vbuffer && m_ibuffer;
}


void    surf_mesh::set_texture( const surf_image_ptr& tex ) {
    m_texture = tex;
}

void    surf_mesh::set_buffer( const surf_vbuffer_ptr& buf ) {
    m_vbuffer = buf;
}

void    surf_mesh::set_buffer( const surf_ibuffer_ptr& buf ) {
    m_ibuffer = buf;
}

//surf_mesh_ptr surf_mesh::clone() const
//{
//    surf_mesh_ptr res = sstl::make_shared<surf_mesh>(get_name());
//    res->set_buffer(get_vbuffer());
//    res->set_buffer(get_ibuffer());
//    res->set_auto_orientation(get_auto_orientation());
//    res->set_offset(get_offset());
//    res->set_texture(get_texture());
//    return res;
//}

size_t  surf_mesh::get_memory_usage() const {
    return m_vbuffer->get_memory_usage() + m_ibuffer->get_memory_usage();
}



void    surf_mesh::render(surf_context_ptr ctx, const surf_vector3& pos) {
    render(ctx,surf_matrix4x4::translate(pos.x, pos.y, pos.z));
}

END_NAMESPACE_SURF

