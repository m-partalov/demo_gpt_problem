//
//  surf_metal_mesh.hpp
//  West3D
//
//  Created by Andrey Naboka on 03/09/15.
//
//

#include "../surf_config.h"
#if defined(USE_METAL_RENDER)

#include "surf_metal_mesh.h"
#include "surf/surf_gl.h"
#include "surf/surf_3d_camera.h"
#include "surf/surf_shader.h"
#include "surf_metal_shader.h"
#include "metal_hardware.h"
#include "surf_metal_buffer.h"
#include "../surf_gl_image.h"
#include "surf_metal_texture.h"

NAMESPACE_SURF_METAL


MTLVertexDescriptor* vertexDescriptorFromDeclaration( const surf_vertex_declaration& vdecl,NSArray <MTLVertexAttribute *> *vertexAttributes) {
    MTLVertexDescriptor *vertexDescriptor      = [MTLVertexDescriptor vertexDescriptor];
    
    for(MTLVertexAttribute * attribute in vertexAttributes)
    {
        const char* comp_name = attribute.name.UTF8String;
        const surf_vertex_declaration::component* comp = vdecl.get_component(comp_name);
        if (!comp) {
            surf_error() << "not found component " << comp_name;
            continue;
        }
        MTLVertexAttributeDescriptor* vdescr = [MTLVertexAttributeDescriptor new];
        vdescr.offset = comp->offset;
        vdescr.format = convert_format(comp->type,comp->amount);
        [vertexDescriptor.attributes setObject:vdescr atIndexedSubscript:attribute.attributeIndex];
        [vdescr release];
    }
    
    vertexDescriptor.layouts[0].stride         = vdecl.vsize;
    vertexDescriptor.layouts[0].stepFunction   = MTLVertexStepFunctionPerVertex;
    return vertexDescriptor;
}



surf_metal_mesh::surf_metal_mesh(const surf_string &name) : surf_mesh(name)
    ,m_vao(new surf_metal_vao())
{
}

surf_metal_mesh::~surf_metal_mesh() {
    delete m_vao;
}

void    surf_metal_mesh::set_buffer( const surf_vbuffer_ptr& buf ) {
    surf_mesh::set_buffer(buf);
    m_vao->reset();
    if (buf) {
        buf->set_debug_name((get_name() + "_vertex").c_str());
    }
}

void    surf_metal_mesh::set_buffer( const surf_ibuffer_ptr& buf ) {
   surf_mesh::set_buffer(buf);
    if (buf) {
        buf->set_debug_name((get_name() + "_index").c_str());
    }
}

static MTLPrimitiveType convert_primitive( surf_primitives_type t) {
    if (t==surf_primitives_type_triangles)
        return MTLPrimitiveTypeTriangle;
    if (t==surf_primitives_type_triangles_strip)
        return MTLPrimitiveTypeTriangleStrip;
    sstl_assert(false);
    return MTLPrimitiveTypeTriangle;
}

void    surf_metal_mesh::render(surf_context_ptr ctx, const surf_matrix4x4& pos)
{
    if (!is_valid()) return;
    
    if (!render_ctx.have_encoder())
    {
        surf_warning() << "[metal] skip render mesh " << get_name();
         return;
    }
    
    surf_shader_program_ptr shader = ctx->get_shader();
    if (!shader)
        return;
    if(!m_vao)
        return;
    surf_metal_shader_program* mshader = static_cast<surf_metal_shader_program*>(shader.get());
    
    if(m_texture)
    {
        if (!m_texture->get_impl()->is_npot_texture()) {
            m_texture->get_impl()->set_tile_flags( surf::tile_flag_both );
        }
        m_texture->get_impl()->bind();
    }
    else
    {
        render_ctx.m_empty_image->bind();
    }
    
    MTLVertexDescriptor* vdescr = m_vao->build(shader, mshader->m_vfunc, m_vbuffer->get_declaration());
    if (!vdescr)
    {
        return;
    }
    const surf_viewport* vp = ctx->get_viewport();

    surf::surf_matrix4x4    wMatrix = pos;
    if (m_auto_orientation == mesh_auto_orientation_rotate_z)
    {
        if (vp)
        {
            vp->make_z_rotated_matrix(wMatrix,m_offset);
        }
    }

    
    surf_matrix4x4 mv = render_ctx.crnt_view_matrix * wMatrix;
    shader->set_uniform(uniform_names::modelViewMatrix_hash, mv);

    surf_matrix4x4 mvp = render_ctx.m_depth_fix_matrix * render_ctx.p_matrix * mv;
    shader->set_uniform(uniform_names::modelViewProjectionMatrix_hash, mvp);

    surf_matrix3x3 normal_matrix(mv);
    normal_matrix = surf_matrix3x3::transpose(normal_matrix.inverse());
    shader->set_uniform(uniform_names::normalMatrix_hash, normal_matrix);
    
    render_ctx.set_ibuffer(static_cast<surf_metal_ibuffer*>(m_ibuffer.get()));
    render_ctx.set_vbuffer(static_cast<surf_metal_vbuffer*>(m_vbuffer.get()));
    

    mshader->bind(m_vao->m_vdecl_hash,vdescr);
    
    [render_ctx.encoder() drawIndexedPrimitives:convert_primitive(m_ibuffer->get_primitives_type())
                                                   indexCount:m_ibuffer->indexes_amount()
                                                    indexType:MTLIndexTypeUInt16
                                                 indexBuffer:render_ctx.m_impl.crntIBuffer
                                            indexBufferOffset:0];
}


END_NAMESPACE_SURF_METAL

#endif
