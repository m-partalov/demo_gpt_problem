#ifndef SURF_GL_SHADER_H_INCLUDED
#define SURF_GL_SHADER_H_INCLUDED

#include "../surf_config.h"
#ifdef USE_OPENGL_RENDER

#include "surf/surf_shader.h"
#include "sstl/sstl_buffer.h"
#include "surf/surf_material.h"

#if defined(USE_DESKTOP_OPENGL)
#ifdef __APPLE__
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#else
#include <GL/gl.h>
#include <GL/glu.h>
#endif //__APPLE__
#endif //USE_DESKTOP_OPENGL


NAMESPACE_SURF_GL



struct surf_gl_vshader : public surf_vshader {
    GLuint      shader;
    surf_string name;
    explicit surf_gl_vshader(const surf_string& name );
    ~surf_gl_vshader() override { if (shader) glDeleteShader(shader); }
    
    bool    set_source( const void* data, size_t size ) override;
};

struct surf_gl_fshader : public surf_fshader {
    GLuint      shader;
    surf_string name;
    explicit surf_gl_fshader(const surf_string& name);
    ~surf_gl_fshader() override { if (shader) glDeleteShader(shader); }
    
    bool    set_source( const void* data, size_t size ) override;
};



template <class T,size_t MAX_SIZE> class static_map {
    size_t num_items;
    typedef std::pair<uint32_t, T> item_t;
    typedef sstl::array<item_t, MAX_SIZE> holder_t;
    holder_t items;
    
public:
    static_map() : num_items(0) {}
    typedef typename holder_t::iterator iterator;
    typedef typename holder_t::const_iterator const_iterator;
    
    void insert(const item_t& item) {
        for (size_t i=0;i<items.size();++i) {
            if (items[i].first == item.first) {
                items[i].second = item.second;
                return;
            }
        }
        sstl_assert(num_items<MAX_SIZE);
        items[num_items] = item;
        ++num_items;
    }
    
    const_iterator find(uint32_t hash) const {
        size_t i = 0;
        for (const_iterator it = items.begin();it!=items.end() && i<num_items;++it,++i) {
            if (it->first == hash) return it;
        }
        return items.end();
    }
    iterator find(uint32_t hash) {
        size_t i = 0;
        for (iterator it = items.begin();it!=items.end() && i<num_items;++it,++i) {
            if (it->first == hash) return it;
        }
        return items.end();
    }
    const_iterator end() const { return items.end(); }
};



struct surf_gl_shader_program : public surf_shader_program {
public:
    explicit surf_gl_shader_program( const surf_string& name );
    ~surf_gl_shader_program() override;
    
    static const int max_attribute_location = 8;
    
    GLuint  prog;
  
    struct uniform_def {
        GLint pos;
        surf_ddword hash;
        uniform_def() : pos(-1),hash(0) {}
        explicit uniform_def(GLint pos) : pos(pos),hash(0) {}
    };
    //std::map<surf_string, GLint>         attribs_loc;
    typedef static_map<GLint,1+1+1+2> attrib_loc_map;
    attrib_loc_map  attribs_loc;
    //std::map<surf_string, uniform_def>   uniforms_loc;
    //std::map<uint32_t, uniform_def>     uniforms_loc;
    typedef static_map<uniform_def,12> uniforms_loc_map;
    uniforms_loc_map    uniforms_loc;
    bool    attribute_locations[max_attribute_location];
    
    uniform_def* get_uniform_def( uint32_t name_djb2_hash ) {
        uniforms_loc_map::iterator it = uniforms_loc.find(name_djb2_hash);
        if (it==uniforms_loc.end())
            return 0;
        return &(it->second);
    }
    
    GLint get_attrib_loc( uint32_t name_djb2_hash ) const {
        sstl_assert(name_djb2_hash);
        attrib_loc_map::const_iterator it = attribs_loc.find(name_djb2_hash);
        if (it==attribs_loc.end())
            return -1;
        return it->second;
    }
    void set_attributes(const surf_vertex_declaration& attr);
    //    GLint get_attrib_loc( const char* name ) const {
    //        attrib_loc_map::const_iterator it = attribs_loc.find(sstl::djb2_hash(name));
    //        if (it==attribs_loc.end())
    //            return -1;
    //        return it->second;
    //    }
    //    GLint get_attrib_loc( const surf_string& name ) const {
    //        attrib_loc_map::const_iterator it = attribs_loc.find(sstl::djb2_hash(name.c_str()));
    //        if (it==attribs_loc.end())
    //            return -1;
    //        return it->second;
    //    }
    void bind();

    static void bind_zero();
    
    static GLenum translate_type(surf_vertex_declaration::component::type_t t) {
        switch (t) {
            case surf_vertex_declaration::component::type_float:
                return GL_FLOAT;
                break;
            case surf_vertex_declaration::component::type_byte:
                return GL_UNSIGNED_BYTE;
                break;
            default:
                sstl_assert(false);
                break;
        }
        return GL_FLOAT;
    }
    
   
        
    static void update_uniform(uniform_def* def, const surf_color& color);
    static void update_uniform(uniform_def* def, const surf_point& pos);
    static void update_uniform(uniform_def* def, const surf_vector3& vector);
    static void update_uniform(uniform_def* def, const surf_vector4& vector);
    static void update_uniform(uniform_def* def, surf_val val);
    static void update_uniform(uniform_def* def, int val);
    static void update_uniform(uniform_def* def, const surf_matrix3x3& m);
    static void update_uniform_a(uniform_def* def, const surf_matrix3x3& m);
    static void update_uniform(uniform_def* def, const surf_matrix4x4* m,size_t amount);
    static void update_uniform(uniform_def* def, const surf_matrix4x4& m);
    static void update_uniform_a(uniform_def* def, const surf_matrix4x4& m);
    static void update_uniform_matrices(uniform_def* def, const float* m,size_t amount);
    static void update_uniform_matrices_3x4(uniform_def* def, const float* m,size_t amount);
    
    bool have_attribute( int loc ) const;
    /// interface 
    bool    link(const bool force_compile_shader = false, const surf_vertex_declaration* vdecl = 0) override;
    
    bool    resolve_uniform( const surf_string& name ) override;
    bool    resolve_attribute( const surf_string& name ) override;
    
    void set_uniform_buffer( uint32_t name_djb2_hash, const surf_uniforms_buffer_ptr& buffr, size_t offset, size_t size ) override;
    /// dont check hash
    void set_uniform_a( uint32_t name_djb2_hash, const surf_matrix3x3& m ) override;
    /// dont check hash
    void set_uniform_a( uint32_t name_djb2_hash, const surf_matrix4x4& m ) override;
    void set_uniform( uint32_t name_djb2_hash, const surf_matrix3x3& m ) override;
    void set_uniform( uint32_t name_djb2_hash, const surf_matrix4x4& m ) override;
    void set_uniform( uint32_t name_djb2_hash, const surf_vector4& v) override;
    void set_uniform( uint32_t name_djb2_hash, const surf_vector3& v) override;
    void set_uniform( uint32_t name_djb2_hash, const surf_point& p) override;
    using surf_shader_program::set_uniform_float;
    void    set_uniform_float( uint32_t name_djb2_hash, float c) override;
    void    set_uniform( uint32_t name_djb2_hash, const surf_color& c) override;
    /// set uniform for non-binded shader, warning: dont use per-frame
    void    not_active_set_texture_slot( const surf_string& name, int val ) override;
    void    active_set_texture_slot( uint32_t name_djb2_hash, int val ) override;
        
};


typedef sstl::shared_ptr<surf_gl_shader_program> surf_gl_shader_program_ptr;



END_NAMESPACE_SURF_GL

#endif /*USE_OPENGL_RENDER*/

#endif /*SURF_GL_SHADER_H_INCLUDED*/
