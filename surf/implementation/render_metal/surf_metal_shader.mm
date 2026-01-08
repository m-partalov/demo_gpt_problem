//
//  surf_metal_shader.cpp
//  West3D
//
//  Created by Andrey Naboka on 07/09/15.
//
//

#include "../surf_config.h"
#if defined(USE_METAL_RENDER)

#include "surf_metal_shader.h"
#include "metal_hardware.h"
#include "surf_metal_buffer.h"

#include <surf/surf_gl.h>
#include <surf/surf_shader.h>
#include <sstl/sstl_hash.h>
#include <surf/surf_material.h>
#include "surf_metal_batching.h"
#import "metal_hardware.h"
#include "surf_metal_buffer_pull.h"
#include "surf_metal_texture.h"

NAMESPACE_SURF_METAL

static MTLVertexFormat convert_from_mtl_data_type_to_mtl_vertex_format(MTLDataType data_type)
{
    switch (data_type) {
        case MTLDataTypeFloat:
            return MTLVertexFormatFloat;
            break;
        case MTLDataTypeFloat2:
            return MTLVertexFormatFloat2;
            break;
        case MTLDataTypeFloat3:
            return MTLVertexFormatFloat3;
            break;
        case MTLDataTypeFloat4:
            return MTLVertexFormatFloat4;
            break;
        case MTLDataTypeInt:
            return MTLVertexFormatInt;
            break;
        case MTLDataTypeUInt:
            return MTLVertexFormatUInt;
            break;
        case MTLDataTypeInt2:
            return MTLVertexFormatInt2;
        case MTLDataTypeUInt2:
            return MTLVertexFormatUInt2;
            break;
        case MTLDataTypeInt3:
            return MTLVertexFormatInt3;
            break;
        case MTLDataTypeUInt3:
            return MTLVertexFormatUInt3;
            break;
        case MTLDataTypeInt4:
            return MTLVertexFormatInt4;
            break;
        case MTLDataTypeUInt4:
            return MTLVertexFormatUInt4;
            break;
        case MTLDataTypeChar:
            sqc_assert(false);
            break;
        case MTLDataTypeChar2:
            return MTLVertexFormatChar2;
            break;
        case MTLDataTypeChar3:
            return MTLVertexFormatChar3;
            break;
        case MTLDataTypeChar4:
            return MTLVertexFormatChar4;
            break;
        case MTLDataTypeUChar:
            sqc_assert(false);
            break;
        case MTLDataTypeUChar2:
            return MTLVertexFormatUChar2;
            break;
        case MTLDataTypeUChar3:
            return MTLVertexFormatUChar3;
            break;
        case MTLDataTypeUChar4:
            return MTLVertexFormatUChar4;
            break;
        default:
            return MTLVertexFormatInvalid;
            break;
    }
    return MTLVertexFormatInvalid;
}

static id<MTLLibrary> load_shader_source( const void* data, size_t size ) {
    NSString *program_source = [[NSString alloc] initWithData:[NSData dataWithBytes:data length:size] encoding:NSUTF8StringEncoding];
    MTLCompileOptions* compile_options = [MTLCompileOptions new];
    
    compile_options.fastMathEnabled = YES;
    #if defined(TARGET_OS_UIKITFORMAC)
        compile_options.languageVersion = MTLLanguageVersion1_1;
    #else
        compile_options.languageVersion = MTLLanguageVersion1_0;
    #endif
    NSError* shader_error = 0;
    id<MTLLibrary> library = [render_ctx.m_impl.device newLibraryWithSource:program_source options:compile_options error:&shader_error];
    [compile_options release];
    if(shader_error)
    {
        surf_error() << "Shader compile error:\n" << shader_error.description.UTF8String;
    }
    [program_source release];
    return library;
}

bool surf_metal_vshader::set_source(const void *data, size_t size) {
    m_library = load_shader_source(data, size);
    return m_library != 0;
}

bool surf_metal_fshader::set_source(const void *data, size_t size) {
    m_library = load_shader_source(data, size);
    return m_library != 0;
}

void surf_metal_shader_program::buffer_uniform::bind() {
    
    id<MTLBuffer> buffer_ = buffer;
    unsigned long offset_ = offset;
    if (!buffer_) {
        buffer_ = render_ctx.m_empty_buffer;
        offset_ = 0;
    }
    
    if (type == surf_metal_buffer_region::buffer_type_vertex) {
        [render_ctx.encoder() setVertexBuffer:buffer_ offset:offset_ atIndex:index];
    } else {
        [render_ctx.encoder() setFragmentBuffer:buffer_ offset:offset_ atIndex:index];
    }
}

void surf_metal_shader_program::set_buffer( uint32_t name_djb2_hash, id<MTLBuffer> buffer, size_t offset, size_t size) {
    buffer_uniform_map::iterator def = m_uniform_buffers.find(name_djb2_hash);
    if (def == m_uniform_buffers.end())
        return;
    
    [def->second.buffer release];
    def->second.buffer = [buffer retain];
    def->second.offset = offset;
}

void surf_metal_shader_program::parse_reflection( MTLRenderPipelineReflection* render_pipeline_reflection ) {
    NSArray <MTLArgument *> *arguments = [render_pipeline_reflection vertexArguments];
    for (MTLArgument * argument in arguments)
    {
        const surf_string argument_name ( [[argument name] UTF8String] );
        const unsigned long argument_index = [argument index];
        switch ([argument type])
        {
            case MTLArgumentTypeBuffer:
            {
                if ([argument bufferDataType] == MTLDataTypeStruct)
                {
                    MTLStructType * buffer_struct_type = [argument bufferStructType];
                    if (buffer_struct_type)
                    {
                        NSArray <MTLStructMember *> *members = [buffer_struct_type members];
                        if ([members count])
                        {
                            surf_string buffer_pull_name(argument_name + "_vertex");
                            
                            uniform_region  region;
                            region.region.reset( new surf_metal_buffer_region([argument bufferDataSize],surf_metal_buffer_region::buffer_type_vertex,[argument bufferAlignment]));
                            region.index = argument_index;
                            
                            m_uniform_regions[buffer_pull_name] = region;
                            
                            for (MTLStructMember * member in members)
                            {
                                surf_string member_name([[member name] UTF8String]);
                                unsigned long member_offset = [member offset];
                                uint32_t name_hash =sstl::djb2_hash(member_name);
                                sstl_assert(m_uniforms.find(name_hash)==m_uniforms.end() && "dublicated uniform");
                                m_uniforms.insert(std::make_pair(name_hash,
                                                                 uniform(region.region,member_offset)));
                                
                            }
                        }
                        
                    }
                }
                else if ([argument index] >= 5)
                {
                    buffer_uniform def(argument_index, surf_metal_buffer_region::buffer_type_vertex);
                    m_uniform_buffers.insert(std::make_pair(sstl::djb2_hash(argument_name),def));
                } else {
                    surf_warning() << "unexpected vertex buffer " << [argument name].UTF8String;
                }
                break;
                
                
            }
            case MTLArgumentTypeTexture:
            {
                const uint32_t texture_hash = sstl::djb2_hash(argument_name);
                texture_uniform texture_def(argument_index);
                m_texture_uniforms.insert(std::make_pair(texture_hash, texture_def));
                break;
            }
            default:
            {
                continue;
            }
        } // switch
    }
    arguments = [render_pipeline_reflection fragmentArguments];
    for (MTLArgument * argument in arguments)
    {
        const surf_string argument_name ( [[argument name] UTF8String] );
        const unsigned long argument_index = [argument index];
        switch ([argument type])
        {
            case MTLArgumentTypeBuffer:
            {
                if ([argument bufferDataType] == MTLDataTypeStruct)
                {
                    MTLStructType * buffer_struct_type = [argument bufferStructType];
                    if (buffer_struct_type)
                    {
                        NSArray <MTLStructMember *> *members = [buffer_struct_type members];
                        if ([members count])
                        {
                            surf_string buffer_pull_name(argument_name + "_fragment");
                            
                            uniform_region  region;
                            region.region.reset( new surf_metal_buffer_region([argument bufferDataSize],surf_metal_buffer_region::buffer_type_fragment,[argument bufferAlignment]));
                            region.index = argument_index;
                            
                            m_uniform_regions[buffer_pull_name] = region;
                            
                            for (MTLStructMember * member in members)
                            {
                                surf_string member_name([[member name] UTF8String]);
                                unsigned long member_offset = [member offset];
                                uint32_t name_hash =sstl::djb2_hash(member_name);
                                sstl_assert(m_uniforms.find(name_hash)==m_uniforms.end() && "dublicated uniform");
                                m_uniforms.insert(std::make_pair(name_hash,
                                                                 uniform(region.region,member_offset)));
                            }
                        }
                    }
                }
                
                else {
                    surf_warning() << "unexpected fragment buffer " << [argument name].UTF8String;
                }
                
            }
            break;
                
            case MTLArgumentTypeTexture:
            {
                const uint32_t name_hash = sstl::djb2_hash(argument_name);
                texture_uniform texture_def(argument_index);
                sstl_assert(m_texture_uniforms.find(name_hash)==m_texture_uniforms.end() && "dublicated texture uniform");
                m_texture_uniforms.insert(std::make_pair(name_hash, texture_def));
                break;
            }
            default:
            {
                continue;
            }
                
        } // switch
    }
}

MTLVertexDescriptor* vertexDescriptorFromDeclaration( const surf_vertex_declaration& vdecl,NSArray <MTLVertexAttribute *> *vertexAttributes);

bool surf_metal_shader_program::link(const bool force_compile_shader, const surf_vertex_declaration* vdecl)
{
    //m_vshader->m_impl->m_library.label = [[NSString stringWithUTF8String:m_name.c_str()] stringByAppendingString:@"_vshader"];
    //m_fshader->m_impl->m_library.label = [[NSString stringWithUTF8String:m_name.c_str()] stringByAppendingString:@"_fshader"];
    
    m_vfunc = [static_cast<surf_metal_vshader*>(m_vshader.get())->m_library newFunctionWithName:@"vertex_main"];
    m_ffunc = [static_cast<surf_metal_fshader*>(m_fshader.get())->m_library newFunctionWithName:@"fragment_main"];

    if (!m_vfunc || !m_ffunc)
        return false;
    
    MTLVertexDescriptor* vertexDescriptor = nil;
    if (vdecl) {
        vertexDescriptor = vertexDescriptorFromDeclaration(*vdecl,m_vfunc.vertexAttributes);
    } else {
        size_t offset = 0;
        vertexDescriptor = [MTLVertexDescriptor vertexDescriptor];
        
        for ( MTLVertexAttribute* attr in m_vfunc.vertexAttributes ) {
            vertexDescriptor.attributes[attr.attributeIndex].offset = offset;
            vertexDescriptor.attributes[attr.attributeIndex].format = convert_from_mtl_data_type_to_mtl_vertex_format(attr.attributeType);
            offset+=sizeof(float)*4;
        }
        vertexDescriptor.layouts[0].stride         = offset;
        vertexDescriptor.layouts[0].stepFunction   = MTLVertexStepFunctionPerVertex;
        
    }
    
    
   
    MTLRenderPipelineDescriptor * renderPipelineDescriptor =  [[[MTLRenderPipelineDescriptor alloc] init] autorelease];
    uint32_t clr_hash =0;
    
    MTLRenderPipelineColorAttachmentDescriptor* colorDescriptor = [[[MTLRenderPipelineColorAttachmentDescriptor alloc] init] autorelease];
    colorDescriptor.pixelFormat = MTLPixelFormatRGBA8Unorm;
    
    renderPipelineDescriptor.colorAttachments[0] = colorDescriptor;
    renderPipelineDescriptor.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
    
    renderPipelineDescriptor.vertexFunction                  = m_vfunc;
    renderPipelineDescriptor.fragmentFunction                = m_ffunc;
    renderPipelineDescriptor.vertexDescriptor  = vertexDescriptor;
    
    
    NSError* create_render_pipeline_error = 0;
    id <MTLRenderPipelineState> new_renderpipeline_state;
    MTLAutoreleasedRenderPipelineReflection reflection = nil;
    new_renderpipeline_state = [[render_ctx.m_impl.device newRenderPipelineStateWithDescriptor:renderPipelineDescriptor
                                                                                       options:MTLPipelineOptionBufferTypeInfo
                                                                                    reflection:&reflection
                                                                                         error:&create_render_pipeline_error] autorelease];
    if (!reflection) {
        surf_error() << "Create render pipeline failed, not created reflection";
        if (create_render_pipeline_error) {
            surf_error() << create_render_pipeline_error.description.UTF8String;
        }
        return false;
    }
    
    if (!new_renderpipeline_state || create_render_pipeline_error)
    {
        surf_error() << "Create render pipeline failed, reason:\n" << create_render_pipeline_error.description.UTF8String;
        return false;
    }
    
    
    if (reflection) parse_reflection(reflection);
    
    
    return true;
}

bool    surf_metal_shader_program::resolve_attribute(const surf_string& name)
{
    return true;
}




bool    surf_metal_shader_program::resolve_uniform(const surf_string& name)
{
    return true;
}



void    surf_metal_shader_program::not_active_set_texture_slot(const surf_string& name, int val)
{
    surf_shader_program::active_set_texture_slot(name, val);
}



void    surf_metal_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_point& p)
{
    uniforms_map::iterator it = m_uniforms.find(name_djb2_hash);
    if (it==m_uniforms.end())
        return;
    it->second.set_data(&p,sizeof(p));
}

void    surf_metal_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_vector3& v)
{
    uniforms_map::iterator it = m_uniforms.find(name_djb2_hash);
    if (it==m_uniforms.end())
        return;
    it->second.set_data(&v,sizeof(v));
}

void surf_metal_shader_program::set_uniform( uint32_t name_djb2_hash, const surf_vector4& v)
{
    uniforms_map::iterator it = m_uniforms.find(name_djb2_hash);
    if (it==m_uniforms.end())
        return;
    it->second.set_data(&v,sizeof(v));
}

void    surf_metal_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_color& c)
{
    uniforms_map::iterator it = m_uniforms.find(name_djb2_hash);
    if (it==m_uniforms.end())
        return;
    it->second.set_data(&c,sizeof(c));
}

void    surf_metal_shader_program::set_uniform_float(uint32_t name_djb2_hash, float v)
{
    uniforms_map::iterator it = m_uniforms.find(name_djb2_hash);
    if (it==m_uniforms.end())
        return;
    it->second.set_data(&v,sizeof(v));
}

void    surf_metal_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_matrix4x4& m)
{
    uniforms_map::iterator it = m_uniforms.find(name_djb2_hash);
    if (it==m_uniforms.end())
        return;
    it->second.set_data(&m,sizeof(m));
}



void surf_metal_shader_program::set_uniform_a(uint32_t name_djb2_hash, const surf_matrix4x4 &m)
{
    set_uniform(name_djb2_hash, m);
}



void surf_metal_shader_program::set_uniform_a(uint32_t name_djb2_hash, const surf_matrix3x3 &m)
{
    set_uniform(name_djb2_hash, m);
}

void surf_metal_shader_program::set_uniform_buffer( uint32_t name_djb2_hash, const surf_uniforms_buffer_ptr& buffer, size_t offset, size_t size )
{
    if (!buffer)
        return;
    surf_metal_ubuffer* ubuffer = static_cast<surf_metal_ubuffer*>(buffer.get());
    set_buffer( name_djb2_hash, ubuffer->buffer, offset, size );
}

void    surf_metal_shader_program::set_uniform(uint32_t name_djb2_hash, const surf_matrix3x3& m)
{
    uniforms_map::iterator it = m_uniforms.find(name_djb2_hash);
    if (it==m_uniforms.end())
        return;
    it->second.set_data(&m,sizeof(m));
}

void surf_metal_shader_program::bind(uint32_t vdecl_hash, MTLVertexDescriptor *vertexDescriptor)
{
    for (uniform_regions_map::iterator it = m_uniform_regions.begin();it!=m_uniform_regions.end();++it) {
        it->second.region->get_pointer();
    }
    uint32_t color_hash;
    const AttachementsDescriptor* attachement = render_ctx.getAttachementDescriptor(color_hash);
    
    id<MTLRenderPipelineState> state = get_pipeline_state(pipeline_hash(color_hash,vdecl_hash),
                                                          attachement,
                                                          vertexDescriptor);
    
    [render_ctx.encoder() setRenderPipelineState:state];
    bind_buffers();
}


void surf_metal_shader_program::bind_buffers() {
    for (uniform_regions_map::iterator it = m_uniform_regions.begin();it!=m_uniform_regions.end();++it) {
        it->second.flush();
    }
    for (buffer_uniform_map::iterator it=m_uniform_buffers.begin();it!=m_uniform_buffers.end();++it) {
        it->second.bind();
    }
    for (texture_uniforms_map::iterator it = m_texture_uniforms.begin();it!=m_texture_uniforms.end();++it) {
        surf_gl_texture_ptr& tex = render_ctx.crnt_texture_units[it->second.index_from];
        if (tex) {
            tex->bind(it->second.index_to);
        } else {
            surf_verbose() << "[metal] texture not set at slot " << it->second.index_from;
        }
    }
}

void surf_metal_shader_program::active_set_texture_slot(uint32_t hash, int val)
{
    texture_uniforms_map::iterator it = m_texture_uniforms.find(hash);
    if (it!=m_texture_uniforms.end()) {
        it->second.index_from = val;
    } else {
        //surf_warning() << "[metal] set unknown texture slot " << val;
    }
}

surf_metal_shader_program::surf_metal_shader_program(const surf_string& name) : surf_shader_program(name) {
    
}


id<MTLRenderPipelineState> surf_metal_shader_program::get_pipeline_state(uint64_t hash,
                                                                      const AttachementsDescriptor* attachements,
                                                                      MTLVertexDescriptor *vertexDescriptor)
{
    pipelines_map_t::iterator it = m_pipelines.find(hash);
    if(it != m_pipelines.end())
        return it->second;
    
    MTLRenderPipelineDescriptor * renderPipelineDescriptor =  [[[MTLRenderPipelineDescriptor alloc] init] autorelease];
    renderPipelineDescriptor.colorAttachments[0] = attachements->color;
    renderPipelineDescriptor.depthAttachmentPixelFormat = attachements->depth_format;
    
    renderPipelineDescriptor.vertexFunction                  = m_vfunc;
    renderPipelineDescriptor.fragmentFunction                = m_ffunc;
    renderPipelineDescriptor.vertexDescriptor  = vertexDescriptor;

    NSError* create_render_pipeline_error = 0;
    id <MTLRenderPipelineState> new_renderpipeline_state = [render_ctx.m_impl.device newRenderPipelineStateWithDescriptor:renderPipelineDescriptor
                                                                                         error:&create_render_pipeline_error];
    

    if (!new_renderpipeline_state || create_render_pipeline_error)
    {
        surf_error() << "Create render pipeline failed, reason:\n" << create_render_pipeline_error.description.UTF8String;
        [create_render_pipeline_error dealloc];
        return 0;
    }
    m_pipelines.insert(std::make_pair(hash, new_renderpipeline_state));
    
    return new_renderpipeline_state;
    
}

END_NAMESPACE_SURF_METAL

#endif
