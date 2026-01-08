//
//  surf_metal_shader.hpp
//  West3D
//
//  Created by Andrey Naboka on 03/09/15.
//
//


#ifndef surf_metal_shader_h
#define surf_metal_shader_h

#include "sstl/sstl_buffer.h"
#include "surf/surf_shader.h"
#include "surf_metal_batching.h"
#import <METAL/MTLLibrary.h>
#import <METAL/MTLRenderPipeline.h>
#include "surf_metal_buffer_pull.h"

NAMESPACE_SURF_METAL

struct AttachementsDescriptor {
    MTLRenderPipelineColorAttachmentDescriptor* color;
    MTLPixelFormat depth_format;
};

class surf_metal_vshader : public surf_vshader {
public:
    surf_metal_vshader(  ) : m_library(0) {}
    ~surf_metal_vshader() { [m_library release]; }
    virtual bool set_source(const void* data, size_t size) override;
    id <MTLLibrary> m_library;
};

class surf_metal_fshader : public surf_fshader {
public:
    surf_metal_fshader(  ) : m_library(0) {}
    ~surf_metal_fshader() { [m_library release]; }
    virtual bool set_source(const void* data, size_t size) override;
    id <MTLLibrary> m_library;
};


namespace uniform_names {
    static const surf_string modelViewProjectionMatrix   = "modelViewProjectionMatrix";
    static const uint32_t modelViewProjectionMatrix_hash = sstl::djb2_hash(modelViewProjectionMatrix.c_str());
    
    static const surf_string viewProjectionMatrix = "viewProjectionMatrix";
    static const uint32_t viewProjectionMatrix_hash = sstl::djb2_hash(viewProjectionMatrix.c_str());

    static const surf_string modelViewMatrix             = "modelViewMatrix";
    static const uint32_t modelViewMatrix_hash           = sstl::djb2_hash(modelViewMatrix.c_str());

    static const surf_string normalMatrix                = "normalMatrix";
    static const uint32_t normalMatrix_hash              = sstl::djb2_hash(normalMatrix.c_str());
    
    static const surf_string alphaRef = "mAlphaCheck";
    static const uint32_t alphaRef_hash  = sstl::djb2_hash(alphaRef.c_str());


};

namespace attribute_names {
    static const  surf_string vPosition    = "vPosition";
    static const  surf_string tPosition    = "tPosition";
    static const  surf_string tPosition1   = "tPosition1";
    static const  surf_string vColor       = "vColor";
    enum predefined_attibutes {
        predefined_vPosition,
        predefined_tPosition,
        predefined_vColor,
        predefined_tPosition1
    };
};


struct surf_metal_shader_program : public surf_shader_program
{
    id<MTLFunction> m_vfunc;
    id<MTLFunction> m_ffunc;
    
    
    union pipeline_hash_t{
        struct {
            uint32_t color_hash     : 32;
            uint32_t vdecl_hash     : 32;
        } c;
        uint64_t    all;
    };
    SSTL_STATIC_ASSERT(sizeof(pipeline_hash_t)==sizeof(uint64_t));
    
    
    static inline uint64_t pipeline_hash(uint32_t color_hash, uint32_t vdecl_hash) {
        pipeline_hash_t hash;
        hash.all = 0;
        hash.c.color_hash = color_hash;
        hash.c.vdecl_hash = vdecl_hash;
        return hash.all;
    }
    typedef std::map<uint64_t, id<MTLRenderPipelineState>> pipelines_map_t;
    
    void bind(uint32_t vdecl_hash, MTLVertexDescriptor *vertexDescriptor);
    void bind_buffers();
    
    id<MTLRenderPipelineState> get_pipeline_state(uint64_t hash,
                                                  const AttachementsDescriptor* attachements,
                                                  MTLVertexDescriptor *vertexDescriptor);
    
    pipelines_map_t m_pipelines;

    

    struct uniform_region
    {
        surf_metal_buffer_region_ptr    region;
        size_t  index;
        void flush() { region->flush(index); }
    };
    typedef std::map<surf::surf_string,uniform_region> uniform_regions_map;
    uniform_regions_map m_uniform_regions;




    /////////////////////////////////////////////////////////////////////////////////////////////////
    /// TEXTURES
    /////////////////////////////////////////////////////////////////////////////////////////////////
    struct texture_uniform
    {
        explicit texture_uniform(unsigned long index)
            :index_to(index)
            ,index_from(0)
        {
        }
        size_t  index_to;
        size_t  index_from;
    };
    typedef std::map<uint32_t, texture_uniform>  texture_uniforms_map;
    texture_uniforms_map m_texture_uniforms;
    /////////////////////////////////////////////////////////////////////////////////////////////////

    

    struct buffer_uniform
    {
        buffer_uniform(unsigned long i, surf_metal_buffer_region::buffer_type t)
            :index(i)
            ,type(t)
            ,buffer(nil)
            ,offset(0)
        {
        }
        
        ~buffer_uniform()
        {
            [buffer release];
        }
        
        unsigned long index;
        surf_metal_buffer_region::buffer_type type;
        id<MTLBuffer> buffer;
        unsigned long       offset;
        void bind();
    };

    typedef std::map<uint32_t, buffer_uniform> buffer_uniform_map;
    buffer_uniform_map m_uniform_buffers;
    
    struct uniform
    {
        uniform(surf_metal_buffer_region_ptr region,
                                  unsigned long offset)
        : region(region)
        , offset(offset)
        {}
        surf_metal_buffer_region_ptr region;
        unsigned long       offset;
        void* get_pointer() { return static_cast<char*>(region->get_pointer())+offset; }
        void set_data(const void* data,size_t size) {
            sstl_assert(offset+size<=region->size);
            ::memcpy(get_pointer(), data, size);
        }
    };

    typedef std::map<uint32_t, uniform> uniforms_map;
    uniforms_map m_uniforms;
    
    
    void parse_reflection( MTLRenderPipelineReflection* reflection );
    void set_buffer( uint32_t name_djb2_hash, id<MTLBuffer> buffer, size_t offset, size_t size );
    
    
    surf_metal_shader_program( const surf_string& name );
    
    virtual bool    link(const bool force_compile_shader = false, const surf_vertex_declaration* vdecl = 0) override;
    
    virtual bool    resolve_uniform( const surf_string& name ) override;
    virtual bool    resolve_attribute( const surf_string& name ) override;
    
    virtual void set_uniform_buffer( uint32_t name_djb2_hash, const surf_uniforms_buffer_ptr& buffr, size_t offset, size_t size ) override;
    /// dont check hash
    virtual void set_uniform_a( uint32_t name_djb2_hash, const surf_matrix3x3& m ) override;
    /// dont check hash
    virtual void set_uniform_a( uint32_t name_djb2_hash, const surf_matrix4x4& m ) override;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_matrix3x3& m ) override;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_matrix4x4& m ) override;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_vector4& v) override;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_vector3& v) override;
    virtual void set_uniform( uint32_t name_djb2_hash, const surf_point& p) override;
    virtual void    set_uniform_float( uint32_t name_djb2_hash, float c) override;
    virtual void    set_uniform( uint32_t name_djb2_hash, const surf_color& c) override;
    /// set uniform for non-binded shader, warning: dont use per-frame
    virtual void    not_active_set_texture_slot( const surf_string& name, int val ) override;
    virtual void    active_set_texture_slot( uint32_t name_djb2_hash, int val ) override;
    
    using surf_shader_program::active_set_texture_slot;
    
};

typedef sstl::shared_ptr<surf_metal_shader_program> surf_metal_shader_program_ptr;

END_NAMESPACE_SURF_METAL

#endif /* surf_metal_shader_h */
