//
//  surf_shader.cpp
//  West3D
//
//  Created by Andrey Kunitsyn on 4/2/13.
//
//

#include "surf_shader.h"
#include "surf_gl.h"
#include "surf_buffer.h"
#include "surf_material.h"


#include <set>
#include "sstl/sstl_hash.h"


NAMESPACE_SURF

SSTL_BEGIN_BASIC_OBJECT(surf_shader_program)
SSTL_END_OBJECT()

surf_shader::surf_shader(  )  {
    
}

surf_shader::~surf_shader() {
   
}

bool    surf_shader::set_source( const char* src ) {
    return set_source( src , ::strlen(src) );
}

bool    surf_shader::set_source( const sstl::sstl_buffer& src ) {
    return set_source( src.data() , src.size() );
}

surf_fshader::surf_fshader() {}
surf_vshader::surf_vshader() {}


surf_shader_program::surf_shader_program(const surf_string& name) :  m_name(name) {
    m_name_hash = sstl::djb2_hash(name.c_str());
}


surf_shader_program::~surf_shader_program() {
    
}

void surf_shader_program::set_shader( const surf_vshader_ptr& shader ) {
    m_vshader = shader;
}
void surf_shader_program::set_shader( const surf_fshader_ptr& shader ) {
    m_fshader = shader;
}




void surf_shader_program::active_set_texture_slot(const surf_string &name, int val)
{
    active_set_texture_slot(sstl::djb2_hash(name), val);
}

void    surf_shader_program::set_uniform_float( const surf_string& name,  float val) {
    set_uniform_float(sstl::djb2_hash(name), val);
}

void    surf_shader_program::set_uniform( const surf_string& name, const surf_point& val) {
    set_uniform(sstl::djb2_hash(name), val);
}

void    surf_shader_program::set_uniform( const surf_string& name, const surf_vector3& val) {
    set_uniform(sstl::djb2_hash(name), val);
}

void    surf_shader_program::set_uniform( const surf_string& name, const surf_vector4& val) {
    set_uniform(sstl::djb2_hash(name), val);
}

void    surf_shader_program::set_uniform( const surf_string& name, const surf_matrix4x4& m ) {
    set_uniform(sstl::djb2_hash(name), m);
}

void    surf_shader_program::set_uniform( const surf_string& name, const surf_matrix3x3& m ) {
    set_uniform(sstl::djb2_hash(name), m);
}

void    surf_shader_program::set_material_uniforms( const surf_material& m ) {
    for (std::map<uint32_t,surf_color>::const_iterator it = m.hash_colors_begin();it!=m.hash_colors_end();++it) {
        set_uniform(it->first, it->second);
    }
    for (std::map<uint32_t,surf_val>::const_iterator it = m.hash_values_begin();it!=m.hash_values_end();++it) {
        set_uniform_float(it->first, it->second);
    }
}

bool    surf_shader_program::resolve_attributes( const surf_vertex_declaration& attr) {
    bool result = true;
    for (surf_vertex_declaration::components_t::const_iterator it = attr.components.begin();it!=attr.components.end();++it) {
        if (!resolve_attribute(it->first)) {
            result = false;
        }
    }
    return result;
}

bool    surf_shader_program::resolve_uniforms( const surf::surf_material& m ) {
    bool result = true;
    for (std::map<surf_string,surf_color>::const_iterator it = m.colors_begin();it!=m.colors_end();++it) {
        if (!resolve_uniform(it->first)) {
            surf_warning() << "[shader] failed resolve uniform: " << it->first;
            result = false;
        }
    }
    for (std::map<surf_string,surf_val>::const_iterator it = m.values_begin();it!=m.values_end();++it) {
        if (!resolve_uniform(it->first)) {
            surf_warning() << "[shader] failed resolve uniform: " << it->first;
            result = false;
        }
    }
    return result;
}



END_NAMESPACE_SURF

