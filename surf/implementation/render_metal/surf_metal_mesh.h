#ifndef SURF_METAL_MESH_H_INCLUDED
#define SURF_METAL_MESH_H_INCLUDED

#include "../surf_config.h"
#ifdef USE_METAL_RENDER

#include "surf/surf_mesh.h"
#include "surf/surf_shader.h"
#include "metal_hardware.h"

NAMESPACE_SURF_METAL

MTLVertexDescriptor* vertexDescriptorFromDeclaration( const surf_vertex_declaration& vdecl,NSArray <MTLVertexAttribute *> *vertexAttributes);

struct surf_metal_vao {
    
    
    surf_metal_vao() : m_vdecl_hash(0) {
        
    }
    ~surf_metal_vao() {
        reset();
    }
    
    uint32_t    m_vdecl_hash;
    std::map<uint32_t,MTLVertexDescriptor*> m_vertex_descriptors;
    
    void reset() {
        for (std::map<uint32_t,MTLVertexDescriptor*>::const_iterator it = m_vertex_descriptors.begin();it!=m_vertex_descriptors.end();++it) {
            [it->second release];
        }
        m_vertex_descriptors.clear();
        m_vdecl_hash = 0;
    }
    MTLVertexDescriptor* build( const surf_shader_program_ptr& shader, id<MTLFunction> vfunc, const surf_vertex_declaration& decl) {
        if (!shader)
        {
            return 0;
        }
            
        std::map<uint32_t,MTLVertexDescriptor*>::iterator it = m_vertex_descriptors.find(shader->get_name_hash());
        if (it!=m_vertex_descriptors.end()) {
            return it->second;
        }
        if (!m_vdecl_hash) {
            for (surf_vertex_declaration::components_t::const_iterator it = decl.components.begin();it!=decl.components.end();++it) {
                m_vdecl_hash <<= 1;
                m_vdecl_hash |= it->second.type;
                m_vdecl_hash <<= 2;
                m_vdecl_hash |= it->second.amount;
            }
        }
        MTLVertexDescriptor * vertexDescriptor = vertexDescriptorFromDeclaration(decl, [vfunc vertexAttributes]);
        m_vertex_descriptors[shader->get_name_hash()] = [vertexDescriptor retain];
        return vertexDescriptor;
    }
};

class surf_metal_mesh : public surf_mesh {
    surf_metal_vao* m_vao;
public:
    surf_metal_mesh(const surf_string& name);
    ~surf_metal_mesh();
    
    virtual void    set_buffer( const surf_vbuffer_ptr& buf ) override;
    virtual void    set_buffer( const surf_ibuffer_ptr& buf ) override;
    
    
    virtual void    render(surf_context_ptr ctx, const surf_matrix4x4& pos ) override;
    virtual surf_mesh_ptr clone() const override {
        surf_metal_mesh* copy = new surf_metal_mesh(get_name());
        copy->set_buffer( m_vbuffer );
        copy->set_buffer( m_ibuffer );
        copy->set_texture( m_texture );
        copy->set_offset( m_offset );
        copy->set_auto_orientation( m_auto_orientation );
        return surf_mesh_ptr( copy );
    }

};

END_NAMESPACE_SURF_METAL

#endif /*USE_METAL_RENDER*/

#endif /*SURF_METAL_MESH_H_INCLUDED*/
