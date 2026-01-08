#include "../surf_config.h"
#if defined(USE_OPENGL_RENDER)

#define SURF_INCLUDED_FROM_SERVER
#include "surf_batching.h"
#include "surf_gl_shader.h"
#include "surf/surf_shader.h"

NAMESPACE_SURF_GL


#if 0
#define LOG(X) surf_info()  << X
#else
#define LOG(X)
#endif



//typedef std::pair<surf_matrix3x3,uint32_t> check_collision_entry;
//typedef std::vector<check_collision_entry> check_collision_entry_list;

//static check_collision_entry_list check_collistions;

//static void check_collision_add(const surf_matrix3x3& m) {
//    uint32_t hash = sstl::djb2_hash_dwords(&m,sizeof(m)/4);
//    for (check_collision_entry_list::const_iterator it = check_collistions.begin();it!=check_collistions.end();++it) {
//        const check_collision_entry& entry = *it;
//        if (memcmp(&m,&entry.first,sizeof(m))==0) return;
//        if (entry.second == hash) {
//            sstl::sstl_dump_mem(&m,sizeof(m));
//            sstl::sstl_dump_mem(&entry.first,sizeof(entry.first));
//            sstl_assert(entry.second!=hash);
//        }


//    }
//    check_collistions.push_back(std::make_pair(m,hash));
//}

//typedef std::pair<surf_matrix4x4,uint32_t> check_collision_entry;
//typedef std::vector<check_collision_entry> check_collision_entry_list;
//
//static check_collision_entry_list check_collistions;
//
//static void check_collision_add(const surf_matrix4x4& m) {
//    uint32_t hash = sstl::djb2_hash_dwords(&m,sizeof(m)/4);
//    sstl_assert(hash!=0);
//    for (check_collision_entry_list::const_iterator it = check_collistions.begin();it!=check_collistions.end();++it) {
//        const check_collision_entry& entry = *it;
//
//        if (memcmp(&m,&entry.first,sizeof(m))==0) {
//            if (entry.second != hash) {
//                sstl::sstl_dump_mem(&m,sizeof(m));
//                sstl_assert(entry.second == hash);
//            }
//            return;
//        }
//        if (entry.second == hash) {
//            sstl::sstl_dump_mem(&m,sizeof(m));
//            sstl::sstl_dump_mem(&entry.first,sizeof(entry.first));
//            sstl_assert(entry.second!=hash);
//        }
//
//
//    }
//    check_collistions.push_back(std::make_pair(m,hash));
//}



surf_gl_fshader::surf_gl_fshader(const surf_string& n) : shader(0),name(n) {
    
}

bool surf_gl_fshader::set_source( const void* data, size_t size ) {
    shader = GLES2::createShader(data,size,GL_FRAGMENT_SHADER);
    if (!name.empty() && shader) {
        //SURF_MARK_GL_OBJECT(GL_FRAGMENT_SHADER,shader,name.c_str());
    }
    return bool(shader);
}

surf_gl_vshader::surf_gl_vshader(const surf_string& n) : shader(0),name(n) {
    
}

bool surf_gl_vshader::set_source( const void* data, size_t size) {
    shader = GLES2::createShader(data,size,GL_VERTEX_SHADER);
    if (!name.empty() && shader) {
        //SURF_MARK_GL_OBJECT(GL_FRAGMENT_SHADER,shader,name.c_str());
    }
    return bool(shader);
}

surf_gl_shader_program::surf_gl_shader_program( const surf_string& name ) : surf_shader_program( name ), prog(0) {
    std::fill(attribute_locations, attribute_locations+max_attribute_location, false);
}

surf_gl_shader_program::~surf_gl_shader_program() {
    if (prog) {
        bind_zero();
        sstl_assert(glIsProgram(prog));
        sstl_assert(glGetError()==GL_NO_ERROR);
        CHECK_GL_ERROR(glDeleteProgram(prog));
    }
}

void surf_gl_shader_program::set_attributes(const surf_vertex_declaration& attr) {
    gl.gl2.resetShaderAttributes();
    for (surf_vertex_declaration::components_t::const_iterator it = attr.components.begin();it!=attr.components.end();++it) {
        GLint loc = get_attrib_loc((GLint)it->second.name_hash);
        if (loc>=0) {
            const surf_vertex_declaration::component* comp = &(it->second);
            LOG("set vertex attribute " << it->first << " " << comp->amount << " : " << comp->offset << "/" << attr.vsize );
            gl.gl2.setShaderAttribute(loc, (GLuint)comp->amount, translate_type(comp->type), false, (GLuint)attr.vsize, (const void*)comp->offset);
        } else {
            //surf_warning() << "set vertex attribure " << it->first << " failed";
        }
    }
    gl.gl2.commitShaderAttributes();
}


bool    surf_gl_shader_program::link(const bool force_compile_shader,const surf_vertex_declaration* vdecl) {
    if (!m_vshader || !m_fshader)
        return false;
    prog = GLES2::createProgram(static_cast<surf_gl_vshader*>(m_vshader.get())->shader,
                                static_cast<surf_gl_fshader*>(m_fshader.get())->shader,
                                m_name.c_str(),2,force_compile_shader);
    return prog != 0;
}

void    surf_gl_shader_program::not_active_set_texture_slot( const surf_string& name, int val ) {
    gl.flush();
    
    GLint current = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &current);
    
    bind();
    surf_gl_shader_program::uniform_def* def = get_uniform_def(sstl::djb2_hash(name.c_str()));
    if (def) {
        surf_gl_shader_program::update_uniform(def, val);
    }
    
    CHECK_GL_ERROR(glUseProgram(current));
}

void surf_gl_shader_program::bind()
{
    CHECK_GL_ERROR( glUseProgram( prog ) );
    gl.gl2.onProgramBound();
}

void surf_gl_shader_program::bind_zero()
{
    CHECK_GL_ERROR(glUseProgram(0));
    gl.gl2.onProgramBound();
}

void surf_gl_shader_program::update_uniform(uniform_def* def, const surf_color& color) {
    surf_dword hash = sstl::djb2_hash_dwords(&color,sizeof(color)/4);
    if (hash!=def->hash) {
        CHECK_GL_ERROR(glUniform4f(def->pos, color.r, color.g, color.b, color.a));
        def->hash = hash;
    }
}
void surf_gl_shader_program::update_uniform(uniform_def* def, const surf_point& pos) {
    surf_dword hash = sstl::djb2_hash_dwords(&pos,sizeof(pos)/4);
    if (hash!=def->hash) {
        CHECK_GL_ERROR(glUniform2f(def->pos, pos.x,pos.y));
        def->hash = hash;
    }
}

void surf_gl_shader_program::update_uniform(uniform_def* def, const surf_vector3& vector) {
    surf_dword hash = sstl::djb2_hash_dwords(&vector, sizeof(vector)/4);
    if (hash != def->hash) {
        CHECK_GL_ERROR(glUniform3fv(def->pos, 1, &vector.x));
        def->hash = hash;
    }
}

void surf_gl_shader_program::update_uniform(uniform_def* def, const surf_vector4& vector) {
    surf_dword hash = sstl::djb2_hash_dwords(&vector, sizeof(vector)/4);
    if (hash != def->hash) {
        CHECK_GL_ERROR(glUniform4fv(def->pos, 1, &vector.x));
        def->hash = hash;
    }
}

void surf_gl_shader_program::update_uniform(uniform_def* def, surf_val val) {
    if (*reinterpret_cast<const surf_dword*>(&val)!=def->hash) {
        CHECK_GL_ERROR(glUniform1f(def->pos, val));
        def->hash = *reinterpret_cast<const surf_dword*>(&val);
    }
}
void surf_gl_shader_program::update_uniform(uniform_def* def, int val) {
    surf_dword hash = sstl::djb2_hash_dwords(&val,sizeof(val)/4);
    if (hash!=def->hash) {
        CHECK_GL_ERROR(glUniform1i(def->pos, val));
        def->hash = hash;
    }
}
void surf_gl_shader_program::update_uniform(uniform_def* def, const surf_matrix3x3& m) {

    //check_collision_add(m);

    surf_dword hash = sstl::djb2_hash_dwords(&m,sizeof(m)/4);
    if (hash!=def->hash) {
        CHECK_GL_ERROR(glUniformMatrix3fv(def->pos,1,GL_FALSE, m.matrix));
        def->hash = hash;
    }
}
void surf_gl_shader_program::update_uniform_a(uniform_def* def, const surf_matrix3x3& m) {
    CHECK_GL_ERROR(glUniformMatrix3fv(def->pos,1,GL_FALSE, m.matrix));
    def->hash = 0;
}
void surf_gl_shader_program::update_uniform(uniform_def* def, const surf_matrix4x4* m,size_t amount) {
    surf_dword hash = sstl::djb2_hash_dwords(m,sizeof(surf_matrix4x4)*amount/4);
    if (hash!=def->hash) {
        CHECK_GL_ERROR(glUniformMatrix4fv(def->pos,(GLsizei)amount,GL_FALSE, m[0].matrix));
        def->hash = hash;
    }
}
void surf_gl_shader_program::update_uniform(uniform_def* def, const surf_matrix4x4& m) {
    //check_collision_add(m);
    surf_dword hash = sstl::djb2_hash_dwords(&m,sizeof(m)/4);
    if (hash!=def->hash) {
        CHECK_GL_ERROR(glUniformMatrix4fv(def->pos,1,GL_FALSE, m.matrix));
        def->hash = hash;
    }
}
void surf_gl_shader_program::update_uniform_a(uniform_def* def, const surf_matrix4x4& m) {
    CHECK_GL_ERROR(glUniformMatrix4fv(def->pos,1,GL_FALSE, m.matrix));
    def->hash = 0;
}
void surf_gl_shader_program::update_uniform_matrices(uniform_def* def, const float* m,size_t amount) {
    surf_ddword hash = reinterpret_cast<surf_ddword>(m);////sstl::djb2_hash_dwords(m,sizeof(float)*16*amount/4);
    if (hash!=def->hash) {
        CHECK_GL_ERROR(glUniformMatrix4fv(def->pos,(GLsizei)amount,GL_FALSE, m));
        def->hash = hash;
    }
}
void surf_gl_shader_program::update_uniform_matrices_3x4(uniform_def* def, const float* m,size_t amount) {
    surf_ddword hash = reinterpret_cast<surf_ddword>(m);////sstl::djb2_hash_dwords(m,sizeof(float)*16*amount/4);
    if (hash!=def->hash) {
        CHECK_GL_ERROR(glUniform4fv(def->pos,(GLsizei)(amount*3), m));
        def->hash = hash;
    }
}

#ifdef SURF_CHECK_GL_CALLS
#define CHECK_SHADER_USING do { \
sstl_assert( prog && "is not initialized shader" ); \
sstl_assert( glIsProgram( prog ) && "is not valid shader" ); \
GLint current = 0; \
glGetIntegerv(GL_CURRENT_PROGRAM, &current); \
sstl_assert( (current == prog) && "use non binded shader" );\
} while(false);
#else
#define CHECK_SHADER_USING
#endif




bool    surf_gl_shader_program::resolve_attribute( const surf_string& name ) {
    if (prog == 0) return false;
    GLint loc = glGetAttribLocation(prog,name.c_str());
    if (loc<0) {
        surf_warning() << "[shader] failed resolve attribute :" << name;
        return false;
    }
    attribs_loc.insert(std::make_pair(sstl::djb2_hash(name.c_str()),loc));
    if (loc<surf_gl_shader_program::max_attribute_location) {
        attribute_locations[loc]=true;
    }
    return true;
}

bool    surf_gl_shader_program::resolve_uniform( const surf_string& name ) {
    if (prog == 0) return false;
    GLint loc = glGetUniformLocation(prog,name.c_str());
    if (loc<0) {
        return false;
    }
    //    GLint max_uniform_location = 256;
    
    //    if (loc>=max_uniform_location) {
    //        return false;
    //    }
    uniforms_loc.insert(std::make_pair(sstl::djb2_hash(name.c_str()), surf_gl_shader_program::uniform_def(loc)));
    return true;
}


void surf_gl_shader_program::active_set_texture_slot(uint32_t name, int val)
{
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name);
    if (def) {
        surf_gl_shader_program::update_uniform(def, val);
    }
}

void    surf_gl_shader_program::set_uniform( uint32_t name_djb2_hash, const surf_point& p) {
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        surf_gl_shader_program::update_uniform(def, p);
    }
}

void    surf_gl_shader_program::set_uniform( uint32_t name_djb2_hash, const surf_vector3& v)  {
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        surf_gl_shader_program::update_uniform(def, v);
    }
}

void    surf_gl_shader_program::set_uniform( uint32_t name_djb2_hash, const surf_vector4& v)  {
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        surf_gl_shader_program::update_uniform(def, v);
    }
}

void    surf_gl_shader_program::set_uniform( uint32_t name_djb2_hash, const surf_color& c) {
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        surf_gl_shader_program::update_uniform(def, c);
    }
}

void    surf_gl_shader_program::set_uniform_float( uint32_t name_djb2_hash, float v) {
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        surf_gl_shader_program::update_uniform(def, v);
    }
}

void    surf_gl_shader_program::set_uniform( uint32_t name_djb2_hash, const surf_matrix4x4& m ) {
    CHECK_SHADER_USING
    
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        //surf_dword old_hash = def->hash;
        surf_gl_shader_program::update_uniform(def, m);
        
        //        surf_matrix4x4 check;
        //        glGetUniformfv(crnt,def->pos,check.matrix);
        //        sstl_assert(sstl::djb2_hash_dwords(&check,sizeof(check)/4) == def->hash);
    } else {
        //sstl_assert(name_djb2_hash!=GLES2::uniform_names::vpMatrix_hash);
    }
    
}



void surf_gl_shader_program::set_uniform_a(uint32_t name_djb2_hash, const surf_matrix4x4 &m)
{
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        surf_gl_shader_program::update_uniform_a(def, m);
    } else {
    }
}

void surf_gl_shader_program::set_uniform_a(uint32_t name_djb2_hash, const surf_matrix3x3 &m)
{
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        surf_gl_shader_program::update_uniform_a(def, m);
    } else {
    }
}

void    surf_gl_shader_program::set_uniform( uint32_t name_djb2_hash, const surf_matrix3x3& m ) {
    CHECK_SHADER_USING
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_djb2_hash);
    if (def) {
        surf_gl_shader_program::update_uniform(def, m);
    }
}

bool    surf_gl_shader_program::have_attribute( int loc ) const {
    if (loc<surf_gl_shader_program::max_attribute_location) {
        return attribute_locations[loc];
    }
    return false;
}


void surf_gl_shader_program::set_uniform_buffer( uint32_t name_hash, const surf_uniforms_buffer_ptr& buffer, size_t offset,
                                             size_t size ) {
    surf_gl_shader_program::uniform_def* def = get_uniform_def(name_hash);
    if (def) {
#ifdef USE_3x4_ANIMATION_MATRIX
        surf_gl_shader_program::update_uniform_matrices_3x4(def, static_cast<const float*>(buffer->lock(true))
                                                            + offset / sizeof(float), size / (sizeof(float)*3*4));
#else
        surf_gl_shader_program::update_uniform_matrices(def,static_cast<const float*>(buffer->lock(true))
                                                        + offset / sizeof(float), size / (sizeof(float)*4*4));
#endif
    }
}

END_NAMESPACE_SURF_GL

#endif /*USE_OPENGL_RENDER*/
