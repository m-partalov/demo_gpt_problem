#ifndef SURF_GL_MESH_H_INCLUDED
#define SURF_GL_MESH_H_INCLUDED

#include "../surf_config.h"
#ifdef USE_OPENGL_RENDER

#define SURF_INCLUDED_FROM_SERVER
#include "surf_batching.h"

#include "surf_gl_shader.h"
#include "../../surf_mesh.h"
#include "../surf_gl_image.h"
#include "surf_gl_buffer.h"

NAMESPACE_SURF_GL

struct mesh_vao  {
    //std::map<surf_string,GLuint> names_per_shader;
    std::map<uint32_t, GLuint> names_hashes_per_shader;
    
    mesh_vao( ) {
        
    }
    ~mesh_vao() {
        reset();
    }
    void reset() {
        gl.setVAO(0);
        for (std::map<uint32_t, GLuint>::const_iterator it = names_hashes_per_shader.begin(); it != names_hashes_per_shader.end(); ++it) {
            CHECK_GL_ERROR(SURF_glDeleteVertexArrays(1, &it->second));
        }
        names_hashes_per_shader.clear();
    }
    bool bind( const surf_shader_program_ptr& prg , const char* mname)  {
    std::map<uint32_t, GLuint>::iterator it = names_hashes_per_shader.find(prg->get_name_hash());
    if (it != names_hashes_per_shader.end()) {
        gl.setVAO(it->second);
        return false;
    }
    gl.setVAO(0);

    GLuint name = 0;
    CHECK_GL_ERROR(SURF_glGenVertexArrays(1,&name));
    if(!name)
    {
        return false;
    }
    gl.setVAO(name);
#ifdef SQC_OPENGL_ES2
    SURF_MARK_GL_OBJECT(GL_VERTEX_ARRAY_OBJECT_EXT, name, mname);
    gl.gl2.clearShaderAttributes();
#endif
    names_hashes_per_shader[prg->get_name_hash()] = name;
    return true;
}
};



static inline GLenum prim_type( surf_primitives_type t ) {
    if (t==surf_primitives_type_triangles_strip) return GL_TRIANGLE_STRIP;
    return GL_TRIANGLES;
}

static void set_crnt_buffer( const surf_vbuffer_ptr& buffer ) {
    if (buffer) {
        sstl_assert(dynamic_cast<surf_gl_vbuffer*>(buffer.get()));
        static_cast<surf_gl_vbuffer*>(buffer.get())->bind();
    } else
        gl.setVBuffer(0);
}

static void set_crnt_buffer( const surf_ibuffer_ptr& buffer ) {
    if (buffer) {
        sstl_assert(dynamic_cast<surf_gl_ibuffer*>(buffer.get()));
        static_cast<surf_gl_ibuffer*>(buffer.get())->bind();
    } else
        gl.setIBuffer(0);
}


class surf_gl_mesh : public surf_mesh {
private:
    mesh_vao*   m_vao;
public:
    surf_gl_mesh( const surf_string& name ) : surf_mesh( name ) , m_vao(0) {
        if (gl.SURF_GL_vertex_array_object_supported()) {
            m_vao = new mesh_vao();
        }
    }
    ~surf_gl_mesh() override {
        delete m_vao;
    }
    
    void    set_buffer( const surf_vbuffer_ptr& buf ) override {
        surf_mesh::set_buffer(buf);
        if (m_vao) m_vao->reset();
    }
    void    set_buffer( const surf_ibuffer_ptr& buf ) override {
        surf_mesh::set_buffer(buf);
        if (m_vao) m_vao->reset();
    }
    
    
    
    
    void    render(surf_context_ptr ctx, const surf_matrix4x4& pos) override {
        if (!is_valid()) return;
#ifdef SQC_OPENGL_ES2
        
        surf_shader_program_ptr shader = ctx->get_shader();
        if (!shader) return;
        sstl_assert(dynamic_cast<surf_gl_shader_program*>(shader.get()));
        gl.flush();
        
        if ( m_vao ) {
            if (m_vao->bind(shader,m_name.c_str())) {
                set_crnt_buffer(m_vbuffer);
                set_crnt_buffer(m_ibuffer);
                static_cast<surf_gl_shader_program*>(shader.get())->set_attributes(m_vbuffer->get_declaration());
                SURF_MARK_GL_OBJECT(GL_VERTEX_ARRAY_OBJECT_EXT, gl.vao, (get_name()+"#"+shader->get_name()).c_str());
            }
        } else {
            set_crnt_buffer(m_vbuffer);
            set_crnt_buffer(m_ibuffer);
            static_cast<surf_gl_shader_program*>(shader.get())->set_attributes(m_vbuffer->get_declaration());
        }
        
        surf_matrix4x4    wMatrix = pos;
        if (m_auto_orientation == mesh_auto_orientation_rotate_z) {
            if (const surf_viewport* vp = ctx->get_viewport()) {
                vp->make_z_rotated_matrix(wMatrix,m_offset);
            }
        }
        
        shader->set_uniform_a( GLES2::uniform_names::vpMatrix_hash , gl.gl2.vpMatrix * wMatrix );
        
        shader->set_uniform( GLES2::uniform_names::vMatrix_hash , gl.gl2.vMatrix * wMatrix);
        shader->set_uniform( GLES2::uniform_names::pMatrix_hash , gl.gl2.pMatrix );
        
        if (const surf_viewport* vp = ctx->get_viewport() ) {
            //shader->set_uniform( GLES2::uniform_names::uCamZ_hash, vp->camZ);
            shader->set_uniform( GLES2::uniform_names::uCamPos_hash, vp->cam_pos);
        }
        
        surf_matrix3x3    nMatrix(wMatrix);// = wvMatrix;
        
        shader->set_uniform( GLES2::uniform_names::nMatrix_hash , nMatrix );
        if (m_texture) {
            m_texture->get_impl()->bind();
            if (!m_texture->get_impl()->is_npot_texture()) {
                m_texture->get_impl()->set_tile_flags( tile_flag_both );
            }
        }
        CHECK_GL_ERROR(glDrawElements(prim_type(m_ibuffer->get_primitives_type()), (GLsizei)m_ibuffer->indexes_amount(), GL_UNSIGNED_SHORT,0));
#endif
    }
    
    
    surf_mesh_ptr clone() const override {
        surf_gl_mesh* copy = new surf_gl_mesh(get_name());
        copy->set_buffer( m_vbuffer );
        copy->set_buffer( m_ibuffer );
        copy->set_texture( m_texture );
        copy->set_offset( m_offset );
        copy->set_auto_orientation( m_auto_orientation );
        return surf_mesh_ptr( copy );
    }

};





END_NAMESPACE_SURF_GL

#endif /*USE_OPENGL_RENDER*/

#endif
