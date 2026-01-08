//
//  surf_shader.h
//  West3D
//
//  Created by Andrey Kunitsyn on 4/2/13.
//
//

#ifndef __West3D__surf_shader__
#define __West3D__surf_shader__

#include "surf_defs.h"
#include "surf_buffer.h"
#include "surf_vector4.h"

#include <stdint.h>

namespace sstl {
    class sstl_buffer;
}

NAMESPACE_SURF


struct dx_context_data;
struct surf_vertex_declaration;
class surf_material;
class surf_mesh;
struct surf_batching;

/// shader base
class surf_shader {
public:
    virtual ~surf_shader();
    
    bool    set_source( const sstl::sstl_buffer& src );
    bool    set_source( const char* src );
    virtual sstl::sstl_buffer_ptr dump_binary() { return sstl::sstl_buffer_ptr(); }
    
protected:
    virtual bool set_source( const void* data, size_t size ) = 0;
	explicit surf_shader();
};

/// vertex shader
class surf_vshader : public surf_shader {
protected:
    explicit surf_vshader();
public:
    
};

/// fragment shader
class surf_fshader : public surf_shader {
protected:
    explicit surf_fshader();
public:
};

/// shader program
class surf_shader_program {
    SSTL_DECLARE_BASIC_OBJECT(surf_shader_program)
protected:
    explicit surf_shader_program( const surf_string& name );
public:
    virtual ~surf_shader_program();
    
    const surf_string& get_name() const { return m_name; }
    uint32_t get_name_hash() const  {return m_name_hash; }
    
    void set_shader( const surf_vshader_ptr& shader );
    void set_shader( const surf_fshader_ptr& shader );
    const surf_vshader_ptr& get_vshader() const { return m_vshader; }
    const surf_fshader_ptr& get_fshader() const { return m_fshader; }
    
    bool    resolve_attributes( const surf_vertex_declaration& );
    bool    resolve_uniforms( const surf::surf_material& m );
    
    void    active_set_texture_slot( const surf_string& name, int val ) ;
    /// prevent wrong function selection
    void    set_uniform_float( const surf_string& name, float val ) ;
    void    set_uniform( const surf_string& name, const surf_point& p); //equal to surf_vector2
    void    set_uniform( const surf_string& name, const surf_vector3& v) ;
    void    set_uniform( const surf_string& name, const surf_vector4& v) ;
    void    set_uniform( const surf_string& name, const surf_matrix4x4& m ) ;
    void    set_uniform( const surf_string& name, const surf_matrix3x3& m ) ;
    
    
    void    set_material_uniforms( const surf_material& m ) ;
    
    
    /// interface
    virtual bool    link(const bool force_compile_shader = false, const surf_vertex_declaration* vdecl = 0) = 0;
    
    virtual bool    resolve_uniform( const surf_string& name ) = 0;
    virtual bool    resolve_attribute( const surf_string& name ) = 0;
    
    virtual void set_uniform_buffer( uint32_t name_djb2_hash, const surf_uniforms_buffer_ptr& buffr, size_t offset, size_t size )  = 0;
    /// dont check hash
    virtual void set_uniform_a( uint32_t name_djb2_hash, const surf_matrix3x3& m )  = 0;
    /// dont check hash
    virtual void set_uniform_a( uint32_t name_djb2_hash, const surf_matrix4x4& m )  = 0;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_matrix3x3& m )  = 0;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_matrix4x4& m )  = 0;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_vector4& v)  = 0;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_vector3& v)  = 0;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_point& p) = 0;
    virtual void    set_uniform_float( uint32_t name_djb2_hash, float c)  = 0;
    virtual void    set_uniform( uint32_t name_djb2_hash, const surf_color& c)  = 0;
    /// set uniform for non-binded shader, warning: dont use per-frame
    virtual void    not_active_set_texture_slot( const surf_string& name, int val )  = 0;
    virtual void    active_set_texture_slot( uint32_t name_djb2_hash, int val )  = 0;
    
private:
    
protected:
    surf_string   m_name;
    uint32_t      m_name_hash;
protected:
    surf_vshader_ptr    m_vshader;
    surf_fshader_ptr    m_fshader;
    
};

END_NAMESPACE_SURF

#endif /* defined(__West3D__surf_shader__) */
