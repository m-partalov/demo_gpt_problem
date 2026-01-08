#include "../surf_config.h"
#ifdef USE_OPENGL_RENDER

#include "surf_gl_server.h"
#define SURF_INCLUDED_FROM_SERVER
#include "surf_batching.h"
#include "surf_gl_shader.h"
#include "surf_gl_buffer.h"
#include "surf_gl_mesh.h"
#include "surf_gl_rendertarget.h"
#include "../surf_gl_image.h"

NAMESPACE_SURF_GL


#if defined(SURF_HAVE_EGL) && defined(SURF_DEBUG_TEXTURES)
extern EGLContext g_egl_main_context;
#endif


surf_gl_server::surf_gl_server( surf_image_loader &l, surf_font_loader &f, surf_smile_service_ptr smile_service ) : surf_graphics_server(l,f, smile_service) {
    init();
}

surf_gl_server::~surf_gl_server() {
    gl.finish();
    gl.deinit();
}

surf_render_api surf_gl_server::get_api() const {
    return surf_render_api_opengl;
}


void surf_gl_server::init_system() {
#ifdef SQC_OPENGL_ES2
    surf_info() << "Init OpenGL ES 2.0 renderer";
#else
    surf_info() << "Init OpenGL ES 1.1 renderer";
#endif
    
    m_renderer = (char*)glGetString(GL_RENDERER);
    surf_info() << "GL version  : " << glGetString(GL_VERSION)		<<surf_endl();
#ifdef SQC_OPENGL_ES2
    surf_info() << "GLSL version  : " << glGetString(GL_SHADING_LANGUAGE_VERSION) <<surf_endl();
#endif
    surf_info() << "GL vendor   : " << glGetString(GL_VENDOR)		<<surf_endl();
    surf_info() << "GL renderer : " << 	m_renderer <<surf_endl();
    
    gl.init_workarounds( );
    
#ifdef SURF_HAVE_EGL
    surf_info() << "GL build with EGL";
#ifdef SURF_DEBUG_TEXTURES
    g_egl_main_context = eglGetCurrentContext();
    surf_error() << "main contecxt: " << (int)g_egl_main_context;
#endif
#endif
    
    surf_info() << "GL extensions : " << surf_endl();
    surf_string extensions = (const char*)glGetString(GL_EXTENSIONS);
    size_t pos = 0;
    while ( true  ) {
        size_t prev = pos;
        pos = extensions.find(' ',pos);
        if (pos != extensions.npos) {
            surf_info() << extensions.substr( prev, pos-prev );
            pos++;
        } else {
            surf_info() << extensions.substr( prev );
            break;
        }
    }
    GLint num_formats = 0;
    
    GLenum *compress_formats = NULL;
    glGetIntegerv( GL_NUM_COMPRESSED_TEXTURE_FORMATS, &num_formats);
    if (num_formats > 0) {
        compress_formats = (GLenum*)sstl_malloc( num_formats * sizeof(GLenum) );
        glGetIntegerv(  GL_COMPRESSED_TEXTURE_FORMATS,
                      (GLint *) compress_formats );
        surf_string other;
        for (GLint i = 0; i < num_formats; ++i) {
            char buf[128];
            ::snprintf(buf, 128, "0x%04X ", compress_formats[i]);
            switch (compress_formats[i]) {
#ifndef USE_DESKTOP_OPENGL
                case GL_COMPRESSED_RGB_PVRTC_2BPPV1_IMG:    surf_info() << "GL_COMPRESSED_RGB_PVRTC_2BPPV1_IMG"; break;
                case GL_COMPRESSED_RGBA_PVRTC_2BPPV1_IMG:   surf_info() << "GL_COMPRESSED_RGBA_PVRTC_2BPPV1_IMG"; break;
                case GL_COMPRESSED_RGB_PVRTC_4BPPV1_IMG:    surf_info() << "GL_COMPRESSED_RGB_PVRTC_4BPPV1_IMG"; break;
                case GL_COMPRESSED_RGBA_PVRTC_4BPPV1_IMG:   surf_info() << "GL_COMPRESSED_RGBA_PVRTC_4BPPV1_IMG"; break;
#endif
                case GL_ETC1_RGB8_OES:                      surf_info() << "GL_ETC1_RGB8_OES"; break;
                case GL_COMPRESSED_RGBA_PVRTC_2BPPV2_IMG:   surf_info() << "GL_COMPRESSED_RGBA_PVRTC_2BPPV2_IMG"; break;
                case GL_COMPRESSED_RGBA_PVRTC_4BPPV2_IMG:   surf_info() << "GL_COMPRESSED_RGBA_PVRTC_4BPPV2_IMG"; break;
                case GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD:    surf_info() << "GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD"; break;
                case GL_ATC_RGB_AMD:                        surf_info() << "GL_ATC_RGB_AMD"; break;
                case GL_ATC_RGBA_EXPLICIT_ALPHA_AMD:        surf_info() << "GL_ATC_RGBA_EXPLICIT_ALPHA_AMD"; break;
                case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:       surf_info() << "GL_COMPRESSED_RGB_S3TC_DXT1_EXT"; break;
                case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:         surf_info() << "GL_COMPRESSED_RGBA_S3TC_DXT1_EXT"; break;
                case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:         surf_info() << "GL_COMPRESSED_RGBA_S3TC_DXT3_EXT"; break;
                case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:         surf_info() << "GL_COMPRESSED_RGBA_S3TC_DXT5_EXT"; break;
                default: {
                    other += buf;
                }break;
            }
        }
        if (!other.empty()) surf_info() << "other compressed formats: " << other;
        sstl_free(compress_formats);
    }
    
    
    GLint units = 0;
    surf_info() << "GL_MAX_TEXTURE_UNITS : " << gl.GetMaxTextureUnits()	<<surf_endl();
    CHECK_GL_ERROR(glGetIntegerv( GL_MAX_TEXTURE_SIZE, &units ));
    surf_info() << "GL_MAX_TEXTURE_SIZE : " << units	<<surf_endl();
#ifdef SQC_OPENGL_ES2
    CHECK_GL_ERROR(glGetIntegerv( GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, &units));
    surf_info() << "GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS : " << units	<<surf_endl();
#ifdef USE_DESKTOP_OPENGL
    CHECK_GL_ERROR(glGetIntegerv( GL_MAX_VERTEX_UNIFORM_COMPONENTS, &units ));
    units/=4;
#else
    CHECK_GL_ERROR(glGetIntegerv( GL_MAX_VERTEX_UNIFORM_VECTORS, &units ));
#endif
    surf_info() << "GL_MAX_VERTEX_UNIFORM_VECTORS : " << units	<<surf_endl();
#endif
#ifdef SURF_CHECK_GL_CALLS
    surf_info() << "SURF_CHECK_GL_CALLS" << surf_endl();
#endif
}

surf_render_interface* surf_gl_server::get_render_interface() {
    return &gl;
}

const surf_render_interface* surf_gl_server::get_render_interface() const {
    return &gl;
}

void    surf_gl_server::finish() {
    
    gl.finish();
}

surf_ibuffer_ptr    surf_gl_server::create_ibuffer( const void* data, size_t size , surf_primitives_type prim_type)  {
    gl.flush();
    gl.setVAO(0);
    GLuint oldBuf = gl.iBuffer;
    GLuint buf = gl.genIBuffer();
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,size,data,GL_STATIC_DRAW);
    gl.setIBuffer(oldBuf);
    return surf_ibuffer_ptr( new surf_gl_ibuffer(buf,size, prim_type) );
}
surf_vbuffer_ptr    surf_gl_server::create_vbuffer( const void* data, size_t size )  {
    gl.flush();
    gl.setVAO(0);
    GLuint oldBuf = gl.vBuffer;
    GLuint buf = gl.genVBuffer();
    glBufferData(GL_ARRAY_BUFFER,size,data,GL_STATIC_DRAW);
    gl.setVBuffer(oldBuf);
    return surf_vbuffer_ptr( new surf_gl_vbuffer(buf,size));
}
surf_uniforms_buffer_ptr surf_gl_server::create_uniforms_buffer( size_t size )  {
    return surf_uniforms_buffer_ptr( new surf_gl_ubuffer( size  ));
};

surf_mesh_ptr surf_gl_server::create_mesh( const surf_string& name ) {
    return surf_mesh_ptr(new surf_gl_mesh(name));
}

surf_fshader_ptr    surf_gl_server::create_fshader( const surf_string& name ) {
    return surf_fshader_ptr(new surf_gl_fshader(name));
}
surf_vshader_ptr    surf_gl_server::create_vshader( const surf_string& name ) {
    return surf_vshader_ptr(new surf_gl_vshader(name));
}
surf_shader_program_ptr surf_gl_server::create_shader_program( const surf_string& name ) {
    return surf_shader_program_ptr(new surf_gl_shader_program(name));
}

inline unsigned int next_pot(unsigned int val) {
    val--;
    val = (val >> 1) | val;
    val = (val >> 2) | val;
    val = (val >> 4) | val;
    val = (val >> 8) | val;
    val = (val >> 16) | val;
    val++;
    return val;
}


surf_rendertarget_ptr surf_gl_server::create_target( surf_dword w, surf_dword h, surf_pixel_format format, surf_rendertarget_mode mode ) {

    bool depht_buffer = mode & surf_rendertarget_enable_depth_buffer;
    if(depht_buffer)
        mode = surf_rendertarget_mode(mode ^ surf_rendertarget_enable_depth_buffer);
    bool stencil_buffer = mode & surf_rendertarget_enable_stencil_buffer;
    if (stencil_buffer)
        mode = surf_rendertarget_mode(mode ^ surf_rendertarget_enable_stencil_buffer);
    if (gl.SURF_GL_framebuffer_object_supported()) {
        surf_val scale = 1.0f;
        if (mode == surf_rendertarget_mode_image_gui)
            scale = 2.0f;
        
        if(!gl.is_NPOT_supported() || gl.workarounds_set.pot_rt)
        {
            w = next_pot(w*scale);
            h = next_pot(h*scale);
        }
        else
        {
            w = w*scale;
            h = h*scale;
        }
        
//        surf_verbose() << "create_target " << w << "x" << h << " scale:" << scale;
        
        surf_image_ptr image;
        surf_gl_image_ptr gl_img;
        surf_gl_texture_ptr texture;
        if (mode!=surf_rendertarget_mode_target) {
            gl_img = new surf_gl_image("rendertarget", this);
            texture = gl.GenerateTexture(format);
            texture->allocate(w, h, 0);
            
            if (!gl_img->create( texture , surf_nsize(w,h), 1.0f / scale )) {
                return surf_rendertarget_ptr();
            }
            image = sstl::make_shared<surf_image>( this, gl_img );
        }
        
        
        surf_rendertarget_opengl_impl* impl =  new surf_rendertarget_opengl_impl(w,h,image,format, this);
        if (!impl->create(texture ? texture->get_id() : 0, depht_buffer) ) {
            delete impl;
            
            
            if ( format == surf_pixel_format_rgba4 ) {
                surf_info() << "try to change pixel format rgba4->rgba8";
                return create_target(w/scale, h/scale, surf_pixel_format_rgba8, surf_rendertarget_mode(mode | (depht_buffer?surf_rendertarget_enable_depth_buffer:0)));
            } else if ( format == surf_pixel_format_rgb8 ) {
                surf_info() << "try to change pixel format rgb8->rgba8";
                return create_target(w/scale, h/scale, surf_pixel_format_rgba8, surf_rendertarget_mode(mode | (depht_buffer?surf_rendertarget_enable_depth_buffer:0)));
            } else if (mode == surf_rendertarget_mode_target) {
                surf_info() << "try to create with texture ";
                return create_target(w/scale, h/scale, format, surf_rendertarget_mode_image);
            }
            
            return surf_rendertarget_ptr();
        }
        return surf_rendertarget_ptr( new surf_rendertarget( impl , scale ) );
    }
    return surf_rendertarget_ptr();
}

bool surf_gl_server::is_compressed_format_supported( surf_compressed_texture_format fmt ) const {
    switch (fmt) {
        case surf_compressed_texture_none:
            return true;
        case surf_compressed_texture_PVRTC_2:
        case surf_compressed_texture_PVRTC_4:
            return surf_gl_extension_supported("GL_IMG_texture_compression_pvrtc");
            break;
            
        case surf_compressed_texture_ETC1:
            return surf_gl_extension_supported("GL_OES_compressed_ETC1_RGB8_texture");
            break;
            
        case surf_compressed_texture_PVRTC2_2:
        case surf_compressed_texture_PVRTC2_4:
            return surf_gl_extension_supported("GL_IMG_texture_compression_pvrtc2");
            break;
            
        case surf_compressed_texture_ATC:
        case surf_compressed_texture_ATC_interpolated:
            return surf_gl_extension_supported("GL_AMD_compressed_ATC_texture");
            break;
            
        default:
            break;
    }
    return false;
}
bool surf_gl_server::is_feature_supported( surf_render_feature feature ) const {
    switch (feature) {
        case surf_render_feature_alpha_test:
            return gl.is_alpha_test_supported();
            break;
            
        default:
            break;
    }
    return false;
}


bool surf_gl_extension_supported(const char* ext)  {
    if (!ext) return true;
    static surf_string all;
    static bool inited = false;
    if (!inited) {
        all = (const char *) glGetString(GL_EXTENSIONS);
        inited = true;
        GLenum err = glGetError();
        if (err!=GL_NO_ERROR) {
            log_gl_error(err);
        }
    }
    return ::strstr( all.c_str(),ext) != 0;
}

#ifdef SQC_OPENGL_ES2

const surf_string  GLES2::uniform_names::vpMatrix       = "vpMatrix";
const surf_string  GLES2::uniform_names::nMatrix        = "nMatrix";

const surf_string  GLES2::uniform_names::vMatrix        = "vMatrix";
const surf_string  GLES2::uniform_names::pMatrix        = "pMatrix";

const surf_string  GLES2::uniform_names::tex0           = "tex0";
const surf_string  GLES2::uniform_names::tex1           = "tex1";
const surf_string  GLES2::uniform_names::alphaRef       = "alphaRef";

const uint32_t GLES2::uniform_names::vpMatrix_hash      = sstl::djb2_hash(GLES2::uniform_names::vpMatrix.c_str());
const uint32_t GLES2::uniform_names::tex0_hash          = sstl::djb2_hash(GLES2::uniform_names::tex0.c_str());
const uint32_t GLES2::uniform_names::tex1_hash          = sstl::djb2_hash(GLES2::uniform_names::tex1.c_str());

const uint32_t GLES2::uniform_names::vMatrix_hash      = sstl::djb2_hash(GLES2::uniform_names::vMatrix.c_str());
const uint32_t GLES2::uniform_names::pMatrix_hash      = sstl::djb2_hash(GLES2::uniform_names::pMatrix.c_str());

const uint32_t GLES2::uniform_names::nMatrix_hash       = sstl::djb2_hash(GLES2::uniform_names::nMatrix.c_str());
const uint32_t GLES2::uniform_names::uCamPos_hash         = sstl::djb2_hash("uCamPos");

const  surf_string GLES2::attribute_names::vPosition    = "vPosition";
const  surf_string GLES2::attribute_names::tPosition    = "tPosition";
const  surf_string GLES2::attribute_names::tPosition1   = "tPosition1";
const  surf_string GLES2::attribute_names::vColor       = "vColor";


#endif


void surf_batching::init_workarounds() {
#ifndef USE_DESKTOP_OPENGL
    surf_string renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    workarounds_set.pot_rt = renderer == "VideoCore IV HW";
    if (workarounds_set.pot_rt) {
        surf_info() << "activate force POT rendertargets workaround";
    }
    workarounds_set.flush_data = (renderer.find("NVIDIA")!=renderer.npos);
    if (workarounds_set.flush_data) {
        surf_info() << "activate glFlush workaround";
    }
    
    workarounds_set.disable_sampler_bias = (renderer.find("GC1000")!=renderer.npos);
    if (workarounds_set.disable_sampler_bias)
        surf_info() << "activate sampler bias workaround";
#endif
}

surf_string surf_translate_gl_error( GLenum error ) {
    switch (error) {
        case GL_INVALID_ENUM:       return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE:      return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION:  return "GL_INVALID_OPERATION";
        case GL_OUT_OF_MEMORY:      return "GL_OUT_OF_MEMORY";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
    }
    std::stringstream ss;
    ss << error;
    return ss.str();
}

void log_gl_error( GLenum error ) {
    surf_error() << "glGetString(GL_EXTENSIONS) GL ERROR : " << surf_translate_gl_error(error) << surf_endl();
}


static surf_batching gl_;
surf_batching& gl(gl_);


END_NAMESPACE_SURF_GL

#endif /*USE_OPENGL_RENDER*/
