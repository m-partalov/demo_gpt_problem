//
//  surf_batching.h
//  aCountry
//
//  Created by Андрей Куницын on 3/15/12.
//  Copyright (c) 2012 __MyCompanyName__. All rights reserved.
//

#include "../surf_config.h"
#if defined(USE_OPENGL_RENDER)

#ifndef aCountry_surf_batching_h
#define aCountry_surf_batching_h

#ifndef SURF_INCLUDED_FROM_SERVER
#error "This file must be not used directly"
#endif

/** internal file
 * @internal
 */

//#define DEBUG_TEX_MEMORY
//#define SURF_DEBUG_TEXTURES
//#define SURF_CHECK_GL_CALLS
//#define SURF_PROFILE_GL_CALLS

#include <iostream>
#include "../../surf_gl.h"
#include "sstl/sstl_defs.h"
#include "../../surf_3d_camera.h"
#include "surf_gl_texture.h"

#include "surf/surf_image_info.h"
#include "surf_gl_texture.h"
#include "../surf_render_interface.h"


#ifdef SURF_PROFILE_GL_CALLS
#include "sstl/sstl_profiler.h"
#endif

#ifdef SURF_DEBUG_TEXTURES
#include <set>
#endif

#ifdef _WIN32
#define GL_GLEXT_PROTOTYPES

//#include <GL/gl.h>
//#include "glext.h"
//#include "glextensions.h"
#include "windows.h"
#include <GL/glew.h>
#endif

#ifndef SQC_OPENGL_ES2

#if defined(__ANDROID__)

#include <GLES/gl.h>
#include <GLES/glext.h>

#elif defined(__BADA__)

#include <string.h>

#include <FGraphicsOpengl.h>
using namespace Osp::Graphics::Opengl;

#elif defined(USE_DESKTOP_OPENGL)
#ifdef __APPLE__
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#else
#include <GL/gl.h>
#endif


#elif defined(__APPLE__)

#import <OpenGLES/ES1/gl.h>
#import <OpenGLES/ES1/glext.h>

#endif /* PLATFORM */

#else /* SQC_OPENGL_ES2 */

#if defined(USE_DESKTOP_OPENGL)
#ifdef __APPLE__
#include <GL/glew.h>
#if 0
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#endif
#else /*__APPLE__*/
//#include <GL/gl.h>
#include <GL/glew.h>
#endif /*__APPLE__*/

#else /*USE_DESKTOP_OPENGL*/

#if defined(__ANDROID__)
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#include <android/api-level.h>

    #if (__ANDROID_API__ >= 9)
    #include <EGL/egl.h>
    #define SURF_HAVE_EGL
    #endif

#else /* iOS */
#if __has_include(<OpenGLES/OpenGLESAvailability.h>)
#import <OpenGLES/ES2/gl.h>
#import <OpenGLES/ES2/glext.h>
#endif
#endif

#endif /*USE_DESKTOP_OPENGL*/

#endif /*SQC_OPENGL_ES2*/

#if defined(USE_DESKTOP_OPENGL)
#define GL_RGBA4_OES GL_RGBA4;
#define GL_RGB565_OES GL_RGB;
#define GL_RGBA8_OES GL_RGBA8;
#define GL_RGB8_OES GL_RGB8;
#ifndef GL_RGB565
#define GL_RGB565   GL_RGB
#endif
#define GL_DEPTH_COMPONENT24_OES GL_DEPTH_COMPONENT24
#ifdef glClearDepthf
#undef glClearDepthf
#endif
#define glClearDepthf glClearDepth

#define RENDERTARGETS_SUPPORTED
/// use GL_OES_framebuffer_object
#define SURF_glGenFramebuffers glGenFramebuffers
#define SURF_glFramebufferTexture2D glFramebufferTexture2D
#define SURF_glGenRenderbuffers glGenRenderbuffers
#define SURF_glBindRenderbuffer glBindRenderbuffer
#define SURF_glRenderbufferStorage glRenderbufferStorage
#define SURF_glGetRenderbufferParameteriv glGetRenderbufferParameteriv
#define SURF_glFramebufferRenderbuffer glFramebufferRenderbuffer
#define SURF_glCheckFramebufferStatus glCheckFramebufferStatus
#define SURF_glDeleteFramebuffers glDeleteFramebuffers
#define SURF_glDeleteRenderbuffers glDeleteRenderbuffers
#define SURF_glBindFramebuffer glBindFramebuffer
#define SURF_GL_FRAMEBUFFER GL_FRAMEBUFFER
#define SURF_GL_FRAMEBUFFER_READ GL_FRAMEBUFFER_READ
#define SURF_GL_FRAMEBUFFER_WRITE GL_FRAMEBUFFER_WRITE
#define SURF_GL_COLOR_ATTACHMENT0 GL_COLOR_ATTACHMENT0
#define SURF_GL_DEPTH_ATTACHMENT GL_DEPTH_ATTACHMENT
#define SURF_GL_RENDERBUFFER GL_RENDERBUFFER
#define SURF_GL_FRAMEBUFFER_COMPLETE GL_FRAMEBUFFER_COMPLETE
#define SURF_GL_FRAMEBUFFER_BINDING GL_FRAMEBUFFER_BINDING
#define SURF_GL_RENDERBUFFER_BINDING GL_RENDERBUFFER_BINDING
#define SURF_GL_RENDERBUFFER_WIDTH GL_RENDERBUFFER_WIDTH
#define SURF_GL_RENDERBUFFER_HEIGHT GL_RENDERBUFFER_HEIGHT
#define SURF_GL_RENDERBUFFER_INTERNAL_FORMAT GL_RENDERBUFFER_INTERNAL_FORMAT
#define SURF_GL_RENDERBUFFER_RED_SIZE GL_RENDERBUFFER_RED_SIZE
#define SURF_GL_RENDERBUFFER_GREEN_SIZE GL_RENDERBUFFER_GREEN_SIZE
#define SURF_GL_RENDERBUFFER_BLUE_SIZE GL_RENDERBUFFER_BLUE_SIZE
#define SURF_GL_RENDERBUFFER_ALPHA_SIZE GL_RENDERBUFFER_ALPHA_SIZE
#define SURF_GL_RGB8_RGBA8_EXTENSION 0
#define SURF_GL_FRAMEBUFFER_OBJECT_EXTENSION 0
#ifdef glOrthof
#undef glOrthof
#endif
#define glOrthof glOrtho
#endif


#include "../lucida_console_regular_8.h"



#define SURF_GL_APPLE_texture_2D_limited_npot_EXTENSION "GL_APPLE_texture_2D_limited_npot"
#define SURF_GL_ARB_TEXTURE_NON_POWER_OF_TWO_EXTENSION "GL_ARB_texture_non_power_of_two"
#define SURF_GL_OES_TEXTURE_NPOT_EXTENSION "GL_OES_texture_npot"


extern void framework_resources_mgr_free_memory();

NAMESPACE_SURF_GL

#if !defined( USE_DESKTOP_OPENGL ) && defined(__APPLE__)
#define SURF_GL_VERTEX_ARRAY_OBJECT_EXTENSION "GL_OES_vertex_array_object"
#define SURF_glGenVertexArrays glGenVertexArraysOES
#define SURF_glDeleteVertexArrays glDeleteVertexArraysOES
#define SURF_glBindVertexArray glBindVertexArrayOES
#elif defined( USE_DESKTOP_OPENGL ) && defined(__APPLE__)
#define SURF_GL_VERTEX_ARRAY_OBJECT_EXTENSION "GL_APPLE_vertex_array_object"
#define SURF_glGenVertexArrays glGenVertexArraysAPPLE
#define SURF_glDeleteVertexArrays glDeleteVertexArraysAPPLE
#define SURF_glBindVertexArray glBindVertexArrayAPPLE
#else
//#define SURF_GL_VERTEX_ARRAY_OBJECT_EXTENSION 0
#define SURF_glGenVertexArrays(a,b) for (int i=0;i<a;++i) (b)[i]=0;
#define SURF_glDeleteVertexArrays(a,b)
#define SURF_glBindVertexArray(a)
#endif

#ifndef GL_VERTEX_ARRAY_OBJECT_EXT
#define GL_VERTEX_ARRAY_OBJECT_EXT                              0x9154
#endif
#ifndef GL_PROGRAM_OBJECT_EXT
#define GL_PROGRAM_OBJECT_EXT                              0x8B40
#endif



#if !defined(SURF_NO_RENDERTARGETS_SUPPORTED) && !defined(RENDERTARGETS_SUPPORTED)
#define RENDERTARGETS_SUPPORTED
#ifdef SQC_OPENGL_ES2
#define SURF_glGenFramebuffers glGenFramebuffers
#define SURF_glFramebufferTexture2D glFramebufferTexture2D
#define SURF_glGenRenderbuffers glGenRenderbuffers
#define SURF_glBindRenderbuffer glBindRenderbuffer
#define SURF_glRenderbufferStorage glRenderbufferStorage
#define SURF_glGetRenderbufferParameteriv glGetRenderbufferParameteriv
#define SURF_glFramebufferRenderbuffer glFramebufferRenderbuffer
#define SURF_glCheckFramebufferStatus glCheckFramebufferStatus
#define SURF_glDeleteFramebuffers glDeleteFramebuffers
#define SURF_glDeleteRenderbuffers glDeleteRenderbuffers
#define SURF_glBindFramebuffer glBindFramebuffer
#define SURF_GL_FRAMEBUFFER GL_FRAMEBUFFER
#define SURF_GL_FRAMEBUFFER_READ GL_FRAMEBUFFER_READ
#define SURF_GL_FRAMEBUFFER_WRITE GL_FRAMEBUFFER_WRITE
#define SURF_GL_COLOR_ATTACHMENT0 GL_COLOR_ATTACHMENT0
#define SURF_GL_DEPTH_ATTACHMENT GL_DEPTH_ATTACHMENT
#define SURF_GL_RENDERBUFFER GL_RENDERBUFFER
#define SURF_GL_FRAMEBUFFER_COMPLETE GL_FRAMEBUFFER_COMPLETE
#define SURF_GL_FRAMEBUFFER_BINDING GL_FRAMEBUFFER_BINDING
#define SURF_GL_RENDERBUFFER_BINDING GL_RENDERBUFFER_BINDING
#define SURF_GL_RENDERBUFFER_WIDTH GL_RENDERBUFFER_WIDTH
#define SURF_GL_RENDERBUFFER_HEIGHT GL_RENDERBUFFER_HEIGHT
#define SURF_GL_RENDERBUFFER_INTERNAL_FORMAT GL_RENDERBUFFER_INTERNAL_FORMAT
#define SURF_GL_RENDERBUFFER_RED_SIZE GL_RENDERBUFFER_RED_SIZE
#define SURF_GL_RENDERBUFFER_GREEN_SIZE GL_RENDERBUFFER_GREEN_SIZE
#define SURF_GL_RENDERBUFFER_BLUE_SIZE GL_RENDERBUFFER_BLUE_SIZE
#define SURF_GL_RENDERBUFFER_ALPHA_SIZE GL_RENDERBUFFER_ALPHA_SIZE
#if defined( GL_EXT_discard_framebuffer ) && !defined( __ANDROID__ )
#define SURF_GL_DISCARD_FRAMEBUFFER glDiscardFramebufferEXT
#endif
#else /*SQC_OPENGL_ES2*/
/// use GL_OES_framebuffer_object
#define SURF_glGenFramebuffers glGenFramebuffersOES
#define SURF_glFramebufferTexture2D glFramebufferTexture2DOES
#define SURF_glGenRenderbuffers glGenRenderbuffersOES
#define SURF_glBindRenderbuffer glBindRenderbufferOES
#define SURF_glRenderbufferStorage glRenderbufferStorageOES
#define SURF_glGetRenderbufferParameteriv glGetRenderbufferParameterivOES
#define SURF_glFramebufferRenderbuffer glFramebufferRenderbufferOES
#define SURF_glCheckFramebufferStatus glCheckFramebufferStatusOES
#define SURF_glDeleteFramebuffers glDeleteFramebuffersOES
#define SURF_glDeleteRenderbuffers glDeleteRenderbuffersOES
#define SURF_glBindFramebuffer glBindFramebufferOES
#define SURF_GL_FRAMEBUFFER GL_FRAMEBUFFER_OES
#define SURF_GL_FRAMEBUFFER_READ GL_FRAMEBUFFER_READ_OES
#define SURF_GL_FRAMEBUFFER_WRITE GL_FRAMEBUFFER_WRITE_OES
#define SURF_GL_COLOR_ATTACHMENT0 GL_COLOR_ATTACHMENT0_OES
#define SURF_GL_DEPTH_ATTACHMENT GL_DEPTH_ATTACHMENT_OES
#define SURF_GL_RENDERBUFFER GL_RENDERBUFFER_OES
#define SURF_GL_FRAMEBUFFER_COMPLETE GL_FRAMEBUFFER_COMPLETE_OES
#define SURF_GL_FRAMEBUFFER_BINDING GL_FRAMEBUFFER_BINDING_OES
#define SURF_GL_RENDERBUFFER_BINDING GL_RENDERBUFFER_BINDING_OES
#define SURF_GL_RENDERBUFFER_WIDTH GL_RENDERBUFFER_WIDTH_OES
#define SURF_GL_RENDERBUFFER_HEIGHT GL_RENDERBUFFER_HEIGHT_OES
#define SURF_GL_RENDERBUFFER_INTERNAL_FORMAT GL_RENDERBUFFER_INTERNAL_FORMAT_OES
#define SURF_GL_RENDERBUFFER_RED_SIZE GL_RENDERBUFFER_RED_SIZE_OES
#define SURF_GL_RENDERBUFFER_GREEN_SIZE GL_RENDERBUFFER_GREEN_SIZE_OES
#define SURF_GL_RENDERBUFFER_BLUE_SIZE GL_RENDERBUFFER_BLUE_SIZE_OES
#define SURF_GL_RENDERBUFFER_ALPHA_SIZE GL_RENDERBUFFER_ALPHA_SIZE_OES
#define SURF_GL_FRAMEBUFFER_OBJECT_EXTENSION "GL_OES_framebuffer_object"
#endif /*SQC_OPENGL_ES2*/
#endif /*SURF_NO_RENDERTARGETS_SUPPORTED*/

#ifndef SURF_GL_RGB8_RGBA8_EXTENSION
#define SURF_GL_RGB8_RGBA8_EXTENSION "GL_OES_rgb8_rgba8"
#endif
static int error_msg_counter = 1000;
#if defined(SURF_CHECK_GL_CALLS)
namespace surf{ namespace opengl { surf_string surf_translate_gl_error( GLenum error ); }}
#if defined(TEST_PERFORMANCE)
#define CHECK_GL_ERROR(Call) do { \
        /*surf_info() << "GL CALL : " << #Call << surf_endl();*/ \
        Call; \
        error_msg_counter--; \
        GLenum err = glGetError(); \
        if (err!=GL_NO_ERROR) { \
            std::stringstream   tempo; \
            tempo <<  #Call << " GL ERROR : " << surf_translate_gl_error(err) << " at " << __FILE__ << ":" << __LINE__ << surf_endl(); \
            if (error_msg_counter > 0) surf_error() << tempo.str();\
            surf_graphics_server::set_debug_text( "GL ERROR", tempo.str() ); \
        } \
    } while (false)
#else
#define CHECK_GL_ERROR(Call) do { \
        Call; \
        error_msg_counter--; \
        GLenum err = glGetError(); \
        if (err!=GL_NO_ERROR) { \
            surf_error() <<  #Call << " GL ERROR : " << ::surf::surf_translate_gl_error(err) << " at " << __FILE__ << ":" << __LINE__ << surf_endl(); \
            if (error_msg_counter > 0) surf_error() << tempo.str();\
        } \
    } while (false)
#endif /*TEST_PERFORMANCE*/
#else /*SURF_CHECK_GL_CALLS*/
#ifdef SURF_PROFILE_GL_CALLS
#define CHECK_GL_ERROR(Call) do { \
        PROFILE_ENTRY_REALTIME(#Call); \
        Call; \
    } while ( false )
#else
#define CHECK_GL_ERROR(Call) Call
#endif
#endif

#if defined(DEBUG) && GL_EXT_debug_label && !defined( __ANDROID__ )
#define SURF_MARK_GL_OBJECT(Type,Object,Name) if (surf_gl_extension_supported("GL_EXT_debug_label")) CHECK_GL_ERROR(glLabelObjectEXT(Type,Object,0,Name));
#else
#define SURF_MARK_GL_OBJECT(Type,Object,Name)
#endif

#if defined(DEBUG) && GL_EXT_debug_marker && !defined( __ANDROID__ )
#define SURF_MARK_GL_GROUP_PUSH(Name) \
    static bool supported = surf_gl_extension_supported("GL_EXT_debug_marker"); \
    if (supported) { \
        CHECK_GL_ERROR(glPushGroupMarkerEXT(0,Name)); \
    }
#define SURF_MARK_GL_GROUP_POP() \
    static bool supported = surf_gl_extension_supported("GL_EXT_debug_marker"); \
    if (supported) { \
        CHECK_GL_ERROR(glPopGroupMarkerEXT()); \
    }
#else
#define SURF_MARK_GL_GROUP_PUSH(Name) (void)Name;
#define SURF_MARK_GL_GROUP_POP()
#endif

#ifndef SURF_GL_DISCARD_FRAMEBUFFER
#define SURF_GL_DISCARD_FRAMEBUFFER(a,b,c)
#define SURF_GL_DISCARD_FRAMEBUFFER_NOT_SUPPORTED
#endif


#ifndef GL_ETC1_RGB8_OES
#define GL_ETC1_RGB8_OES 0x8D64
#endif

#ifndef GL_COMPRESSED_RGBA_PVRTC_2BPPV2_IMG
#define GL_COMPRESSED_RGBA_PVRTC_2BPPV2_IMG 0x9137
#endif

#ifndef GL_COMPRESSED_RGBA_PVRTC_4BPPV2_IMG
#define GL_COMPRESSED_RGBA_PVRTC_4BPPV2_IMG 0x9138
#endif

#ifndef GL_DEPTH_COMPONENT16_NONLINEAR_NV
#define GL_DEPTH_COMPONENT16_NONLINEAR_NV 0x8E2C
#endif

#ifndef GL_ATC_RGB_AMD
#define GL_ATC_RGB_AMD                        0x8C92
#endif
#ifndef GL_ATC_RGBA_EXPLICIT_ALPHA_AMD
#define GL_ATC_RGBA_EXPLICIT_ALPHA_AMD        0x8C93
#endif
#ifndef GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD
#define GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD    0x87EE
#endif

#ifndef GL_COMPRESSED_RGB_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGB_S3TC_DXT1_EXT     0x83F0
#endif
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT    0x83F1
#endif
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT3_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT    0x83F2
#endif
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT5_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT    0x83F3
#endif


#ifndef GL_ALPHA_TEST_QCOM
#define GL_ALPHA_TEST_QCOM 0x0BC0
#endif

#ifndef GL_WRITEONLY_RENDERING_QCOM
#define GL_WRITEONLY_RENDERING_QCOM                      0x8823
#endif


#ifndef GL_BINNING_CONTROL_HINT_QCOM
#define GL_BINNING_CONTROL_HINT_QCOM                      0x8FB0
#endif

#ifndef GL_CPU_OPTIMIZED_QCOM
#define GL_CPU_OPTIMIZED_QCOM                      0x8FB1
#endif

#ifndef GL_GPU_OPTIMIZED_QCOM
#define GL_GPU_OPTIMIZED_QCOM                      0x8FB2
#endif


#ifdef GL_EXT_texture_storage
#define SURF_glTexStorage2D glTexStorage2DEXT
#else
#define SURF_glTexStorage2D(a,b,c,d,e) do {} while(false)
#endif

surf_string surf_translate_gl_error( GLenum error ) ;
void log_gl_error( GLenum error ) ;
bool surf_gl_extension_supported(const char* ext) ;



#ifdef SQC_OPENGL_ES2
END_NAMESPACE_SURF_GL
#include "surf_gles2.h"
NAMESPACE_SURF_GL
#endif

#if 1
#define QUAD_VERTEXES 4
#define DUBLICATE_VERTEXES
#define DRAW_2D_WITH_INDEXES
#else
#define QUAD_VERTEXES 6
#define DUBLICATE_VERTEXES \
    *vtx=vtx[-1]; \
    ++vtx; \
    *vtx=vtx[-3]; \
    ++vtx; 
#endif
static const bool    use_VBO_for_indexes = true;
static const int MAX_TEXTURE_UNITS = 5; // #INFO: if you want to change this value you must change surf_brush_mode_unit_mask = 7 << surf_brush_mode_unit_offset
void convert_to_gl_format(GLenum &format, GLenum &type, surf_pixel_format surf_format);
surf_gl_texture_ptr create_gl_direct_texture();
/// OpenGL implementation
/// @internal
struct surf_batching : public surf_render_interface {
    
private:
    unsigned int m_flush_counter;
    bool m_is_NPOT_supported;
    
public:
    unsigned int pop_flush_counter() override
    {
        unsigned int flush_counter = m_flush_counter;
        m_flush_counter = 0;
        return flush_counter;
    }
    inline bool is_NPOT_supported() const
    {
#ifdef SQC_OPENGL_ES2
            return true;
#else // #ifdef SQC_OPENGL_ES2

            static bool is_NPOT_supported = surf_gl_extension_supported(SURF_GL_APPLE_texture_2D_limited_npot_EXTENSION) ||
                surf_gl_extension_supported(SURF_GL_ARB_TEXTURE_NON_POWER_OF_TWO_EXTENSION) ||
                surf_gl_extension_supported(SURF_GL_OES_TEXTURE_NPOT_EXTENSION) ||
                surf_gl_extension_supported("NV_texture_npot_2D_mipmap");    /// for buggy tegra
            return true;
#endif // #ifdef SQC_OPENGL_ES2
    }
    
    inline bool is_alpha_test_supported() const {
        sstl_assert(!need_initialize);
#ifdef SQC_OPENGL_ES2
        return m_alpha_func;
#else
        return true;
#endif
    }
    
    inline static bool is_QCOM_writeonly_rendering_supported() {
        //return false;
        static bool supported = surf_gl_extension_supported("GL_QCOM_writeonly_rendering");
        return supported;
    }
    
    inline static bool is_QCOM_binning_control_supported() {
        //return false;
        static bool supported = surf_gl_extension_supported("GL_QCOM_binning_control");
        return supported;
    }
    
    surf_nsize calc_texture_size(const surf_nsize& origin_texture_size, bool allow_npot) const override
    {
        if(!is_NPOT_supported() || !allow_npot)
        {
            surf_nsize corrected_size(1, 1);
            
            while( corrected_size.cx < origin_texture_size.cx ) corrected_size.cx <<= 1;
            while( corrected_size.cy < origin_texture_size.cy ) corrected_size.cy <<= 1;
            
            return corrected_size;
        }
        return origin_texture_size;
    }
    
    static const size_t MAX_VERTICES = 512;
  
    struct vertex {
        GLfloat x,y;
        GLfloat tx,ty;
        unsigned char color[4];
    };
    static const size_t vertex_size = sizeof( vertex );

    struct vertex3d {
        GLfloat x,y,z;
        GLfloat tx,ty;
        unsigned char color[4];
    };
    static const size_t vertex3d_size = sizeof( vertex3d );
    
    typedef GLshort index;
    
    GLuint SURF_RENDERBUFFER_FORMAT_RGBA8;
    GLuint SURF_RENDERBUFFER_FORMAT_RGB8;
    GLuint SURF_RENDERBUFFER_FORMAT_RGBA4;
    GLuint SURF_RENDERBUFFER_FORMAT_RGB565;
    GLuint SURF_RENDERBUFFER_FORMAT_DEPTH_COMPONENT;
    bool   need_initialize;

    vertex* vertexes;
    size_t  vertexes_size;
    
    vertex3d* vertexes3d;
    size_t  vertexes3d_size;
    
    float* tex2coords;
    size_t  tex2coords_size;
    
    struct element_def {
        GLenum type;
        int indexes_per_element;
        GLuint  iBuffer;
        index*   indexes_ptr;
    };
    element_def*    crntElements;
    size_t  primitivesAmount;
    element_def elementsQuads;
    element_def elementsLines;
    element_def elementsTriangles;
    
    GLuint  crntTexture;
    bool    crntTextureFont;
    GLuint  crntTextureUnits[MAX_TEXTURE_UNITS - 1];
    unsigned char crntColor[4];
    unsigned char prevColor[4];
    bool    blendEnabled;
    bool    crntPremultiplied;
    bool    drawWithBrush;
    surf_brush_mode brushMode;
    GLuint  brushTexture;
    bool    brushDrawed;
    bool    drawToTarget;

    bool    alphatestEnabled;
    GLfloat alphatestValue;
    
    bool    faceCullEnabled;

    surf_gl_texture_ptr debug_texture;
    
    struct shadowInfo
    {
        shadowInfo()
            :draw(false)
        {
        }
        shadowInfo(bool d, const surf_color& c, const surf_size& o)
            : draw(d)
            , color(c)
            , offset(o)
        {
        }
        bool        draw;
        surf_color  color;
        surf_size   offset;
    };
    
    bool        shadowDraw;
    surf_color  shadowColor;
    surf_size   shadowOffset;
    shadowInfo prevShadow;
                
    size_t      shadowVIndex;
    
    surf_nsize   windowSize;
    GLenum      m_last_graphics_error;
    GLenum      m_first_graphics_error;
     
    GLuint mainFramebuffer;
    GLuint currentFramebuffer;
    
    GLuint vBuffer;
    GLuint iBuffer;

    GLuint vao;
    
    bool        m_is_depth_test_enabled;
    bool        m_is_depth_write_enabled;
                
    bool        m_is_stencil_test_enabled;
    
    bool        crntClipEnabled;
    surf_nrect  crntClipRect;
    
    bool    inFrame;
    
    size_t  data_submitted;
    
       
#ifdef SQC_OPENGL_ES2
    GLES2   gl2;
#endif
#ifndef	GLAPIENTRY
#define GLAPIENTRY
#endif
	typedef void  (GLAPIENTRY *AlphaFunc_t)(GLenum func, GLclampf ref);
    AlphaFunc_t m_alpha_func;
    GLenum  m_alpha_test_enable;
    
    
    surf_val  depth_offset_factor;
    surf_val  depth_offset_units;
    
    surf_batching()
        :m_last_graphics_error(GL_NO_ERROR)
        ,m_first_graphics_error(GL_NO_ERROR)
        ,m_flush_counter(0)
    {
        m_alpha_func = 0;
        m_alpha_test_enable = 0;
        
        m_is_NPOT_supported = false;
        
        crnt_viewport = 0;
        iBuffer = 0;
        vBuffer = 0;
        vao = 0;
        data_submitted = 0;

        depth_offset_factor = 0.0f;
        depth_offset_units = 0.0f;
        
#ifdef USE_DESKTOP_OPENGL
        SURF_RENDERBUFFER_FORMAT_DEPTH_COMPONENT = GL_DEPTH_COMPONENT16;
#else
        SURF_RENDERBUFFER_FORMAT_DEPTH_COMPONENT = GL_DEPTH_COMPONENT16;
#endif
        
#ifdef SQC_OPENGL_ES2
        SURF_RENDERBUFFER_FORMAT_RGBA8 = GL_RGBA4;
        SURF_RENDERBUFFER_FORMAT_RGB8 = GL_RGB565;
        SURF_RENDERBUFFER_FORMAT_RGBA4 = GL_RGBA4;
        SURF_RENDERBUFFER_FORMAT_RGB565 = GL_RGB565;
#else
        SURF_RENDERBUFFER_FORMAT_RGBA8 = GL_RGBA4_OES;
        SURF_RENDERBUFFER_FORMAT_RGB8 = GL_RGB565_OES;
        SURF_RENDERBUFFER_FORMAT_RGBA4 = GL_RGBA4_OES;
        SURF_RENDERBUFFER_FORMAT_RGB565 = GL_RGB565_OES;
#endif
        
        need_initialize = true;
        vertexes = new vertex[MAX_VERTICES];
        vertexes3d = new vertex3d[MAX_VERTICES];
        tex2coords = new float[MAX_VERTICES*2];
        vertexes_size = 0;
        vertexes3d_size = 0;
        tex2coords_size = 0;
        
        elementsLines.type = GL_LINES;
        elementsLines.indexes_per_element  = 2;
        elementsQuads.type = GL_TRIANGLES;
        elementsQuads.indexes_per_element = 3;
        elementsTriangles.type = GL_TRIANGLES;
        elementsTriangles.indexes_per_element = 3;

#ifdef DEBUG_TEX_MEMORY
        real_textures_mem_usage = 0;
        real_textures_count = 0;
#endif
        mainFramebuffer = 0;
        currentFramebuffer = 0;
        
        m_is_depth_test_enabled     = false;
        m_is_depth_write_enabled    = false;
        
        m_is_stencil_test_enabled   = false;

        crnt_viewport = 0;
        crnt_view_matrix = surf_matrix4x4::identity;
        
        
    }
    
    surf_dword get_depht_component_bytes() const {
        switch(SURF_RENDERBUFFER_FORMAT_DEPTH_COMPONENT){
            case(GL_DEPTH_COMPONENT16): return 2;
            case(GL_DEPTH_COMPONENT16_NONLINEAR_NV): return 2;
#ifdef USE_DESKTOP_OPENGL
            case(GL_DEPTH_COMPONENT24): return 3;
#else
            case(GL_DEPTH_COMPONENT24_OES): return 3;
#endif
        }
        sstl_assert(false && "Wrong depth component format!");
        
        return 0;
    }
    
    ~surf_batching() {
        delete[] vertexes;
        delete[] vertexes3d;
        delete[] tex2coords;
    }
    
    void init_workarounds();
                
    
    ////// implementation
    
    bool is_need_invert_vertical_target_image() const override { return true; }
    
    //virtual void begin_frame( const surf_nsize& size, bool draw ) = 0;
    //virtual void end_frame( bool draw ) = 0;
    
    void clear(const surf_color &clr, bool depth, float depth_val) override {
        flush();
        CHECK_GL_ERROR(glClearColor(clr.r, clr.g, clr.b, clr.a));
        if (depth) {
            CHECK_GL_ERROR(glDepthMask(GL_TRUE));
            CHECK_GL_ERROR(glClearDepthf(depth_val));
            CHECK_GL_ERROR(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
            CHECK_GL_ERROR(glDepthMask(GL_FALSE));
        } else {
            CHECK_GL_ERROR(glClear(GL_COLOR_BUFFER_BIT));
        }
    }
    void clear_depth( float depth_val ) override {
        CHECK_GL_ERROR(glDepthMask(GL_TRUE));
        CHECK_GL_ERROR(glClearDepthf(depth_val));
        CHECK_GL_ERROR(glClear(GL_DEPTH_BUFFER_BIT));
        CHECK_GL_ERROR(glDepthMask(GL_FALSE));
    }
    void clear_stencil( unsigned int mask, int val ) override {
        CHECK_GL_ERROR(glStencilMask(mask));
        CHECK_GL_ERROR(glClearStencil(val));
        CHECK_GL_ERROR(glClear(GL_STENCIL_BUFFER_BIT));
    }
    void reset_to_2d() override {
        setVAO(0);
        setVBuffer(0);
    }
                
    //virtual void flush() = 0;
    
    void begin_marked_group( const char* name ) override {
        markGroupBegin(name);
    }
    void end_marked_group(const char* name) override {
        markGroupEnd(name);
    }
    
                
    surf_texture_ptr create_texture(surf_pixel_format fmt) override {
        return GenerateTexture( fmt );
    }
    
    void release_texture( surf_texture_ptr& texture ) override {
        flush();
        surf_gl_texture_ptr tex( texture ?
                                sstl::static_pointer_cast<surf_gl_texture>(texture) :
                                surf_gl_texture_ptr());
        ReleaseTexture(tex);
        texture.reset();
    }
                
    void set_texture( const surf_texture_ptr& texture, bool is_font , bool premultiplied = true ) override {
        sstl_assert(sstl::dynamic_pointer_cast<surf_gl_texture>(texture) || !texture);
        SetTexture( texture ?
                   sstl::static_pointer_cast<surf_gl_texture>(texture) :
                   surf_gl_texture_ptr(), is_font, premultiplied);
    }
    void set_texture_unit( const surf_texture_ptr& texture, unsigned int slot ) override {
        sstl_assert(sstl::dynamic_pointer_cast<surf_gl_texture>(texture) || !texture);
        SetTextureUnit( texture ?
                       sstl::static_pointer_cast<surf_gl_texture>(texture) :
                       surf_gl_texture_ptr(), slot);
    }

    //virtual surf::surf_nsize calc_texture_size(const surf_nsize& size, bool allow_npot) const = 0;
    bool check_error(const surf_string& texture_name, surf_pixel_format format) override {
        GLenum error_code = glGetError();
        
        if( error_code != GL_NO_ERROR ) {
            std::stringstream tempo;
            tempo
            << "failed to create texture: \"" << texture_name << "\" "
            << (is_format_reduced(format) ? " redused " : "full" )
            << " error = " << surf_translate_gl_error(error_code) << surf_endl();
            
            
            surf_error() << tempo.str();
            set_last_graphics_error(error_code);
#ifdef TEST_PERFORMANCE
            surf_graphics_server::set_debug_text( "GL ERROR", tempo.str() );
#endif
            
            if(error_code == GL_OUT_OF_MEMORY)
            {
                framework_resources_mgr_free_memory();
            }
            return true;
        }
        return false;
    }
                
    void set_stencil_test_enabled( bool enabled ) override {
        SetStencilTest(enabled);
    }
    
    bool get_stencil_test_enabled() override {
        return m_is_stencil_test_enabled;
    }
                
    void set_stencil_func( surf_stencil_func func, int val, unsigned int mask ) override {
        flush();
        GLenum f = get_gl_stencil_func(func);
        CHECK_GL_ERROR(glStencilFunc(f, val, mask));
    }
                
    void set_stencil_mask( unsigned int mask ) override {
        flush();
        CHECK_GL_ERROR(glStencilMask(mask));
    }
                
    void set_stencil_op( surf_stencil_op fail, surf_stencil_op zfail, surf_stencil_op pass ) override {
        flush();
        GLenum f = get_gl_stencil_op(fail);
        GLenum zf = get_gl_stencil_op(zfail);
        GLenum p = get_gl_stencil_op(pass);
        CHECK_GL_ERROR(glStencilOp(f, zf, p));
    }
    
    void set_blend_enabled(bool enabled) override {
        SetBlendEnabled(enabled);
    }
    void begin_shadow( const surf_color& color, const surf_size& offset ) override {
        beginShadow(color, offset);
    }
    void set_blend_type( surf_blend_type type ) override {
        setBlendType(type);
    }
    void end_shadow() override {
        endShadow();
    }
    void begin_draw_text() override {
        BeginDrawText();
    }
    void end_draw_text() override {
        EndDrawText();
    }
    void draw_quad( const float* text_coords, const float* vertexes , const surf_image_corners_color* colors = 0 ) override {
        if (!colors) {
            DrawQuad(text_coords, vertexes);
        } else {
            DrawQuad(text_coords, vertexes, *colors);
        }
    }
    void draw_quad_3d( const surf_vector2* text_coords, const surf_vector3* vertexes ) override {
        DrawImage3d(vertexes, text_coords);
    }
    void draw_quad_nc(float x, float y, float w, float h, float tx, float ty, float tw, float th) override {
        DrawQuad_nc(x, y, w, h, tx, ty, tw, th);
    }
    
    void draw_quad_nc_gradient(float x, float y, float w, float h, float tx, float ty, float tw, float th, const surf_color& up_color, const surf_color& down_color) override
    {
        DrawQuad_nc_gradient(x, y, w, h, tx, ty, tw, th, up_color, down_color);
    }
    
    void draw_quad(float x, float y, float w, float h, float tx, float ty, float tw, float th) override {
        DrawQuad(x, y, w, h, tx, ty, tw, th);
    }
    void draw_triangles( const surf_texture_ptr& texture, const surf_image_point* points, size_t amount ) override {

        const surf_nsize& texture_raw_size = texture ? texture->get_size() : surf_nsize(1, 1);
        
        surf_val iw = 1.0f / texture_raw_size.cx;
        surf_val ih = 1.0f / texture_raw_size.cy;
        const surf_image_point* pnt = points;
        
        endShadow();
        if (drawWithBrush && brushDrawed) SetNoBrush();
        beginPrimitives( &elementsTriangles );
        if ( vertexes_size + amount > MAX_VERTICES ) flush();
        
        sstl_assert(amount<MAX_VERTICES);
        sstl_assert((amount%3)==0);
        
        const size_t indx = vertexes_size;
        vertexes_size += amount;
        
        surf_batching::vertex* vtx = &(vertexes[indx]);
        
        
        for (size_t i=0;i<amount;++i) {
            
            crnt_transform.transform(pnt->dst.x,pnt->dst.y,vtx->x,vtx->y);
            vtx->tx = pnt->src.x * iw;
            vtx->ty = pnt->src.y * ih;
            
            const float premul = pnt->color.a;
            vtx->color[0]=pnt->color.r*crntColor[0]*premul;
            vtx->color[1]=pnt->color.g*crntColor[1]*premul;
            vtx->color[2]=pnt->color.b*crntColor[2]*premul;
            vtx->color[3]=crntColor[3]*premul;
            
            ++pnt;
            ++vtx;
        }
        
        primitivesAmount += amount / 3;
    }
    void draw_lines_3d( const std::vector<surf_vector3>& data ) override {
        Draw3dLines(data);
    }
    void draw_lines( const std::vector<surf_vector2>& data) override {
        DrawLines(data);
    }
                
    void reset_matrix() override {
        ResetMatrix();
    }
                
    void set_brush_mode(const float* coordinates, const surf_texture_ptr& tex, surf_brush_mode mode ) override {
        SetBrushMode(coordinates,
                     sstl::static_pointer_cast<surf_gl_texture>(tex), mode, tex ? tex->is_npot() : false);
    }
    void set_no_brush() override {
        SetNoBrush();
    }
    void draw_debug_text() override {
        DrawDebugText();
    }
    
    void draw_debug_rect(const surf_point& pos, const surf_size& size, const surf_color& clr) override {
        DrawRect(pos, size, clr);
    }
                
    void set_viewport( const surf_viewport* view_port  ) override {
        SetViewPort(view_port);
    }
    void set_line_width( float w ) override {
        flush();
        CHECK_GL_ERROR(glLineWidth( w ));
    }
    //virtual void set_clip_rect( bool enabled, const surf_rect& rect ) = 0;
    //virtual void set_color( const surf_color& color ) = 0;
    
    void set_depth_test( bool enable_test, bool enable_write ) override {
        SetDephtTest(enable_test, enable_write);
    }
    void set_polygon_offset( surf_val factor, surf_val units) override {
        SetPoligonOffset(factor, units);
    }
    void set_face_cull( bool enable ) override {
        SetFaceCull(enable);
    }
    void set_color_mask( bool red,  bool green,  bool blue,  bool alpha) override {
        SetColorMask(red, green, blue, alpha);
    }
    void set_projection_matrix( const surf_matrix4x4& m ) override {
        SetProjectionMatrix(m);
    }
    void set_view_matrix( const surf_matrix4x4& m) override {
        crnt_view_matrix = m;
        SetViewMatrix(m);
    }
    void set_alpha_test( bool enabled, surf_val value ) override {
        SetAlphaTest(enabled, value);
    }
    bool is_alpha_test_enabled() const override {
        return alphatestEnabled;
    }
    surf_val get_alpha_test_ref_value() const override {
        return alphatestValue;
    }

    void set_line_smooth( bool enabled ) override {
        flush();
#ifndef SQC_OPENGL_ES2
        if( enabled ) {
            CHECK_GL_ERROR(glEnable( GL_LINE_SMOOTH ));
        }
        else {
            CHECK_GL_ERROR(glDisable( GL_LINE_SMOOTH ));
        }
#endif
    }
                
     
    void set_shader( const surf_shader_program_ptr& shader ) override {
        setProgram(shader);
    }
    surf_shader_program_ptr get_shader() const override {
        return gl2.custom;
    }
    
    size_t get_max_vertexes() const override {
        return MAX_VERTICES;
    }
    size_t get_max_texture_units() const override {
        return MAX_TEXTURE_UNITS;
    }
                
    bool    get_last_graphics_error(surf_string& error_msg) override {
        GLenum res = m_last_graphics_error;
        m_last_graphics_error = GL_NO_ERROR;
        if (res!=GL_NO_ERROR) {
            error_msg = surf_translate_gl_error(res);
            return true;
        }
        return false;
    }
    bool    get_first_graphics_error(surf_string& error_msg) override {
        if (m_first_graphics_error) {
            error_msg = surf_translate_gl_error(m_first_graphics_error);
        }
        return m_first_graphics_error != GL_NO_ERROR;
    }
                
    ////////
    
    void set_last_graphics_error(GLenum error) {
        m_last_graphics_error = error;
        if (m_first_graphics_error == GL_NO_ERROR)
            m_first_graphics_error = error;
    }
    
    static GLenum get_gl_stencil_op( surf_stencil_op op )  {
        switch (op) {
            case surf_stencil_keep:
                return GL_KEEP;
            case surf_stencil_zero:
                return GL_ZERO;
            case surf_stencil_replace:
                return GL_REPLACE;
            case surf_stencil_incr:
                return GL_INCR;
            case surf_stencil_incr_wrap:
                return GL_INCR_WRAP;
            case surf_stencil_decr:
                return GL_DECR;
            case surf_stencil_decr_wrap:
                return GL_DECR_WRAP;
            case surf_stencil_invert:
                return GL_INVERT;
            default:
                return GL_KEEP;
        }
    }
                
    static GLenum get_gl_stencil_func( surf_stencil_func func )  {
        switch (func) {
            case surf_stencil_never:
                return GL_NEVER;
            case surf_stencil_less:
                return GL_LESS;
            case surf_stencil_lequal:
                return GL_LEQUAL;
            case surf_stencil_greater:
                return GL_GREATER;
            case surf_stencil_gequal:
                return GL_GEQUAL;
            case surf_stencil_equal:
                return GL_EQUAL;
            case surf_stencil_notequal:
                return GL_NOTEQUAL;
            case surf_stencil_always:
                return GL_ALWAYS;
            default:
                return GL_ALWAYS;
        }
    }
        
    static bool SURF_GL_vertex_array_object_supported()  {
        //return false;
#ifdef SURF_GL_VERTEX_ARRAY_OBJECT_EXTENSION
        static bool supported = surf_gl_extension_supported(SURF_GL_VERTEX_ARRAY_OBJECT_EXTENSION);
        return supported;
#else
        return false;
#endif
    }

    static bool SURF_GL_texture_storage_supported()  {
        static bool supported = surf_gl_extension_supported("GL_EXT_texture_storage");
        return supported;
    }
    
    static bool SURF_GL_discard_framebuffer_supported() {
#ifndef SURF_GL_DISCARD_FRAMEBUFFER_NOT_SUPPORTED
        static bool supported = surf_gl_extension_supported("GL_EXT_discard_framebuffer");
        return supported;
#else
        return false;
#endif
    }
    
    static bool SURF_GL_framebuffer_object_supported() {
#ifdef SQC_OPENGL_ES2
        return true;
#else
        static bool supported = surf_gl_extension_supported(SURF_GL_FRAMEBUFFER_OBJECT_EXTENSION);
        return supported;
#endif
    }
    
    template <class T>
    static T surf_get_gl_func_pointer(const char* name) {
#ifdef SURF_HAVE_EGL
        surf_info() << "[render] try resolve function pointer: " << name;
        return reinterpret_cast<T>(eglGetProcAddress(name));
#endif
        return T(0);
    }
    
    /// reset state (initialize)
    void reset() {
        crntTexture = 0;
        crntTextureUnits[0]=crntTextureUnits[1]=crntTextureUnits[2]=0;
        primitivesAmount = 0;
        crntColor[0]=crntColor[1]=crntColor[2]=crntColor[3]=255.0f;
        prevColor[0]=prevColor[1]=prevColor[2]=prevColor[3]=255.0f;
        crnt_transform = surf_transform();
        blendEnabled = true;
        crntPremultiplied = true;
        CHECK_GL_ERROR(glEnable(GL_BLEND));
        CHECK_GL_ERROR(glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA));
        drawWithBrush = false;
        shadowDraw = false;
        brushTexture = 0;
        brushMode = surf_brush_mode_unknown;
        alphatestEnabled = false;
        faceCullEnabled = false;
#ifdef SQC_OPENGL_ES2
        gl2.SetAlphaTest(false,1.0f);
#endif
        alphatestValue = 1.0f;
        crntTextureFont = false;
        set_clip_rect(false, crntClipRect);
        crntClipEnabled = false;
        inFrame = false;
        crnt_viewport = 0;
        vao = 0;
    }
    
    void ResetMatrix() {
        if (crnt_viewport)
        {
            CHECK_GL_ERROR(glViewport(crnt_viewport->rect.x, crnt_viewport->rect.y, crnt_viewport->rect.cx, crnt_viewport->rect.cy));
        }
        else
        {
            CHECK_GL_ERROR(glViewport(0, 0, windowSize.cx, windowSize.cy));
        }
    
#ifndef SQC_OPENGL_ES2
        if (viewport) {
            CHECK_GL_ERROR(glMatrixMode(GL_PROJECTION));
            const surf::surf_matrix4x4 &projection = viewport->projecton;
            CHECK_GL_ERROR(glLoadMatrixf(projection.matrix));
            CHECK_GL_ERROR(glMatrixMode(GL_MODELVIEW));
            const surf::surf_matrix4x4 &view = viewport->view_matrix;
            CHECK_GL_ERROR(glLoadMatrixf(view.matrix));
        } else {
            CHECK_GL_ERROR(glMatrixMode(GL_PROJECTION));
            CHECK_GL_ERROR(glLoadIdentity());
            CHECK_GL_ERROR(glOrthof(0, float(windowSize.cx), 0, float(windowSize.cy), -1.0f, 1.0f));
            CHECK_GL_ERROR(glMatrixMode(GL_MODELVIEW));
            CHECK_GL_ERROR(glLoadMatrixf(view_matrix.matrix));
        }
#else
        if (crnt_viewport) {
            gl2.setMatrixes(crnt_viewport->projecton,crnt_viewport->view_matrix);
        } else {
            gl2.setOrthoMatrix(windowSize,crnt_view_matrix);
        }
#endif
    }
    
    void SetViewPort( const surf_viewport* view_port ) {
        flush();
        this->crnt_viewport = view_port;
        ResetMatrix();
    }
    
    void SetViewMatrix( const surf_matrix4x4& m ) {
        flush();
        crnt_view_matrix = m;
        ResetMatrix();
    }
    
    void SetColorMask(const bool red, const bool green, const bool blue, const bool alpha) {
		flush();
        CHECK_GL_ERROR(glColorMask(red, green, blue, alpha));
    }
    void SetProjectionMatrix( const surf_matrix4x4& m ) {
        flush();
        ResetMatrix();
        gl2.setMatrixes(m,crnt_view_matrix);
    }


    void init() {
        if (need_initialize) {

#ifdef USE_DESKTOP_OPENGL
            glewInit();
#endif
            reset();


            
            
#ifdef _WIN32
            glewInit();
            //getGLExtensionFunctions().resolve();
#endif
            
            surf_info() << "[render] checking extensions";
            need_initialize = false;
            if (surf_gl_extension_supported(SURF_GL_RGB8_RGBA8_EXTENSION)) {
                surf_info() << "[render] supported GL_OES_rgb8_rgba8";
                SURF_RENDERBUFFER_FORMAT_RGB8 = GL_RGB8_OES;
                SURF_RENDERBUFFER_FORMAT_RGBA8 = GL_RGBA8_OES;
            } else {
                if ( surf_gl_extension_supported("GL_OES_required_internalformat") ) {
                    surf_info() << "[render] supported GL_OES_required_internalformat";
                    SURF_RENDERBUFFER_FORMAT_RGBA8 = GL_RGBA8_OES;
                } else if ( surf_gl_extension_supported("GL_ARM_rgba8") ) {
                    surf_info() << "[render] supported GL_ARM_rgba8";
                    SURF_RENDERBUFFER_FORMAT_RGBA8 = GL_RGBA8_OES;
                }
            }
            
            if (is_NPOT_supported()) {
                surf_info() << "[render] supported NPOT textures";
            }
            
            if (surf_gl_extension_supported("GL_OES_depth24")) {
                SURF_RENDERBUFFER_FORMAT_DEPTH_COMPONENT = GL_DEPTH_COMPONENT24_OES;
                surf_info() << "[render] supported GL_DEPTH_COMPONENT24_OES";
            }
            else if (surf_gl_extension_supported("GL_NV_depth_nonlinear")) {
                SURF_RENDERBUFFER_FORMAT_DEPTH_COMPONENT = GL_DEPTH_COMPONENT16_NONLINEAR_NV;
                surf_info() << "[render] supported GL_DEPTH_COMPONENT16_NONLINEAR_NV";
            }
    
            if (surf_gl_extension_supported("GL_QCOM_alpha_test")) {
                surf_info() << "[render] supported GL_QCOM_alpha_test";
                m_alpha_func = surf_get_gl_func_pointer<AlphaFunc_t>("glAlphaFuncQCOM");
                m_alpha_test_enable = GL_ALPHA_TEST_QCOM;
                if (m_alpha_func) {
                    surf_info() << "[render] function glAlphaFuncQCOM resolved";
                }
            } else {
#ifdef USE_DESKTOP_OPENGL
                surf_info() << "[render] supported glAplhaTest";
                m_alpha_func = &glAlphaFunc;
                m_alpha_test_enable = GL_ALPHA_TEST;
#endif
            }
            
            if (is_QCOM_binning_control_supported()) {
                surf_info() << "[render] supported GL_QCOM_binning_control";
            }
            
            
            
            elementsQuads.iBuffer = 0;
            size_t elements_amount = MAX_VERTICES / 4 ;
            size_t bufferSize = elements_amount * 3 * 2;
            index* data = new index[bufferSize];
            size_t indx = 0;
            size_t pos = 0;
            for (size_t i=0;i<elements_amount;++i) {
                data[pos++] = indx + 0;
                data[pos++] = indx + 1;
                data[pos++] = indx + 2;
                data[pos++] = indx + 2;
                data[pos++] = indx + 1;
                data[pos++] = indx + 3;
                indx+=4;
            }
            if (use_VBO_for_indexes) {
                elementsQuads.indexes_ptr = 0;
                elementsQuads.iBuffer = genIBuffer();
                glBufferData(GL_ELEMENT_ARRAY_BUFFER,bufferSize*sizeof(index),data,GL_STATIC_DRAW);
                delete [] data;
            } else {
                elementsQuads.indexes_ptr = data;
            }
            
            {
                elementsTriangles.iBuffer = 0;
                size_t elements_amount = MAX_VERTICES / 3 ;
                size_t bufferSize = elements_amount * 3;
                index* data = new index[bufferSize];
                size_t indx = 0;
                size_t pos = 0;
                for (size_t i=0;i<elements_amount;++i) {
                    data[pos++] = indx + 0;
                    data[pos++] = indx + 1;
                    data[pos++] = indx + 2;
                    indx+=3;
                }
                if (use_VBO_for_indexes) {
                    elementsTriangles.indexes_ptr = 0;
                    elementsTriangles.iBuffer = genIBuffer();
                    glBufferData(GL_ELEMENT_ARRAY_BUFFER,bufferSize*sizeof(index),data,GL_STATIC_DRAW);
                    delete [] data;
                } else {
                    elementsTriangles.indexes_ptr = data;
                }
            }
            
            elementsLines.iBuffer = 0;
            elements_amount = MAX_VERTICES / 2;
            bufferSize = elements_amount * 2;
            data = new index[bufferSize];
            indx = 0;
            pos = 0;
            for (size_t i=0;i<elements_amount;++i) {
                data[pos++] = indx+0;
                data[pos++] = indx+1;
                indx+=2;
            }
            
            if (use_VBO_for_indexes) {
                elementsLines.indexes_ptr = 0;
                elementsLines.iBuffer = genIBuffer();
                glBufferData(GL_ELEMENT_ARRAY_BUFFER,bufferSize*sizeof(index),data,GL_STATIC_DRAW);
                delete [] data;
            } else {
                elementsLines.indexes_ptr = data;
            }
            
            

#ifdef SQC_OPENGL_ES2
            gl2.init();
#endif
        }
    }
    
    void begin_frame(const surf_nsize& screen_size , bool drawing ) override {
        if (drawing) {
            windowSize = screen_size;
        }
        crntClipRect = surf_nrect(surf_npoint(),screen_size);
        crntClipEnabled = true;
        
        init();
        
        reset();
        
        CHECK_GL_ERROR(glBlendFunc(crntPremultiplied ? GL_ONE : GL_SRC_ALPHA,   
                                   GL_ONE_MINUS_SRC_ALPHA));

        CHECK_GL_ERROR(glEnable(GL_BLEND));

        crnt_blend_type = crntPremultiplied ? surf_blend_premultiplied : surf_blend_alpha;
        
        glViewport(0, 0, screen_size.cx, screen_size.cy);
        
        crnt_view_matrix = surf_matrix4x4::identity;
        
#ifndef SQC_OPENGL_ES2
        CHECK_GL_ERROR(glEnableClientState(GL_COLOR_ARRAY));
        CHECK_GL_ERROR(glEnableClientState(GL_TEXTURE_COORD_ARRAY));
        CHECK_GL_ERROR(glEnableClientState(GL_VERTEX_ARRAY));
        CHECK_GL_ERROR(glDisableClientState(GL_NORMAL_ARRAY));
        CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE));
        CHECK_GL_ERROR(glDisable(GL_ALPHA_TEST));
        CHECK_GL_ERROR(glDisable(GL_FOG));
        
        CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE1));
        CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE1));
        CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, 0));
        CHECK_GL_ERROR(glDisable(GL_TEXTURE_2D));
        CHECK_GL_ERROR(glDisableClientState(GL_TEXTURE_COORD_ARRAY));
        
//        CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE2));
//        CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE2));
//        CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, 0));
//        CHECK_GL_ERROR(glDisable(GL_TEXTURE_2D));
//        CHECK_GL_ERROR(glDisableClientState(GL_TEXTURE_COORD_ARRAY));
//        
//        CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE3));
//        CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE3));
//        CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, 0));
//        CHECK_GL_ERROR(glDisable(GL_TEXTURE_2D));
//        CHECK_GL_ERROR(glDisableClientState(GL_TEXTURE_COORD_ARRAY));
        
        CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE0));
        CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE0));
        
        CHECK_GL_ERROR(glMatrixMode(GL_TEXTURE));
        CHECK_GL_ERROR(glLoadIdentity());
        CHECK_GL_ERROR(glMatrixMode(GL_PROJECTION));
        CHECK_GL_ERROR(glLoadIdentity());
        CHECK_GL_ERROR(glOrthof(0, float(screen_size.cx), 0, float(screen_size.cy), -1.0f, 1.0f));
        CHECK_GL_ERROR(glMatrixMode(GL_MODELVIEW));
        CHECK_GL_ERROR(glLoadIdentity());
        CHECK_GL_ERROR(glColor4f(1, 1, 1, 1));
            CHECK_GL_ERROR(glDisable(GL_ALPHA_TEST));
        
#else

#if defined(USE_DESKTOP_OPENGL)
        CHECK_GL_ERROR(glDisableClientState(GL_COLOR_ARRAY));
        CHECK_GL_ERROR(glDisableClientState(GL_TEXTURE_COORD_ARRAY));
        CHECK_GL_ERROR(glDisableClientState(GL_VERTEX_ARRAY));
        CHECK_GL_ERROR(glDisableClientState(GL_NORMAL_ARRAY));
#endif

        gl2.setOrthoMatrix(screen_size,crnt_view_matrix);
        gl2.beginFrame();
#endif
        CHECK_GL_ERROR(glDisable(GL_DITHER));
        CHECK_GL_ERROR(glDisable(GL_STENCIL_TEST));
        CHECK_GL_ERROR(glDisable(GL_DEPTH_TEST));
        CHECK_GL_ERROR(glDepthMask(GL_FALSE));
        CHECK_GL_ERROR(glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE));
   
        vao = 0;
        if (SURF_GL_vertex_array_object_supported()) {
            CHECK_GL_ERROR(SURF_glBindVertexArray(0));
        }
        //surf_verbose() << "VAO: begin frame:";
        
        vBuffer = 0;
        CHECK_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, 0));
        iBuffer = 0;
        CHECK_GL_ERROR(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0));
       
        CHECK_GL_ERROR(glDisable(GL_CULL_FACE));

#ifndef ANDROID
        /// @todo move to platform-specific code
        //if ( mainFramebuffer==0 )
        CHECK_GL_ERROR(glGetIntegerv(SURF_GL_FRAMEBUFFER_BINDING,(GLint*)&mainFramebuffer));
#endif
        currentFramebuffer = mainFramebuffer;
        inFrame = true;
        
        
        if (is_QCOM_binning_control_supported()) {
            //CHECK_GL_ERROR(glHint(GL_BINNING_CONTROL_HINT_QCOM, GL_CPU_OPTIMIZED_QCOM));
        }
    }
    
    void end_frame( bool drawing ) override {
        flush();
        if (drawing) {
            GLenum err = glGetError();
            if (err!=GL_NO_ERROR) {
                surf_error() << "GL ERROR : " << surf_translate_gl_error(err) << surf_endl();
                set_last_graphics_error(err);
                
                if (err == GL_INVALID_FRAMEBUFFER_OPERATION)
                {
                    GLenum fb_status = SURF_glCheckFramebufferStatus(SURF_GL_FRAMEBUFFER);
                    surf_string descr;
                    GLES2::frameBufferInvalidTranslate(fb_status, descr);
                    if (descr == "")
                    {
                        surf_error() << "FBO ERROR : " << fb_status;
                    }
                    else
                    {
                        surf_error() << "FBO ERROR : " << descr;
                    }
                }
            }
        }

        sstl_assert(!crntClipEnabled);
        sstl_assert(currentFramebuffer==mainFramebuffer);
        setVAO(0);
        setIBuffer(0);
#ifdef SQC_OPENGL_ES2
        gl2.endFrame();
#endif
        inFrame = false;
    }
    
    void setVAO(GLuint v)  {
        if (v!=vao) {
            
            flush();
            if (vao==0) {
                setIBuffer(0);
                setVBuffer(0);
            }
            vao = v;
            
            if (SURF_GL_vertex_array_object_supported()) {
                //surf_verbose() << "VAO: set vao:" << vao;
                CHECK_GL_ERROR(SURF_glBindVertexArray(vao));
            }
            if (vao==0) {
#ifdef SQC_OPENGL_ES2
                gl2.clearShaderAttributes();
#endif
            }
        }
    }
    
    /// flush buffer ( do-draw )
    void flush() override {
        if ( primitivesAmount == 0 ) return;
        ++m_flush_counter;
        const vertex* v = &vertexes[0];
        
        if (vao!=0) {
            vao = 0;
            if (SURF_GL_vertex_array_object_supported()) {
                //surf_verbose() << "VAO: set vao:" << vao;
                CHECK_GL_ERROR(SURF_glBindVertexArray(vao));
            }
        }
#ifndef SQC_OPENGL_ES2
        
        
        if (vertexes3d_size!=0) {
            sstl_assert(vertexes_size==0);
            const vertex3d* v = &vertexes3d[0];
            CHECK_GL_ERROR(glVertexPointer(3, GL_FLOAT, vertex3d_size , &(v->x)));
            CHECK_GL_ERROR(glTexCoordPointer(2, GL_FLOAT, vertex3d_size, &(v->tx)));
            CHECK_GL_ERROR(glColorPointer(4, GL_UNSIGNED_BYTE, vertex3d_size, v->color));
        } else {
            sstl_assert(vertexes3d_size==0);
            CHECK_GL_ERROR(glVertexPointer(2, GL_FLOAT, vertex_size , &(v->x)));
            CHECK_GL_ERROR(glTexCoordPointer(2, GL_FLOAT, vertex_size, &(v->tx)));
            CHECK_GL_ERROR(glColorPointer(4, GL_UNSIGNED_BYTE, vertex_size, v->color));
        }

        if (drawWithBrush) {
            sstl_assert(tex2coords_size==vertexes_size*2);
            CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE1));
            CHECK_GL_ERROR(glTexCoordPointer(2, GL_FLOAT, 0, &tex2coords[0]));
            CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE0));
        }
#else
        gl2.resetShaderAttributes();
        
        if (vertexes3d_size!=0) {
            sstl_assert(vertexes_size==0);
            const vertex3d* v = &vertexes3d[0];
            gl2.simple3dData(vertex3d_size,&(v->x), &(v->tx),v->color);
        } else {
            gl2.simpleData(vertex_size,&(v->x), &(v->tx),v->color);
        }
        if (drawWithBrush) {
            gl2.tex2Data(&tex2coords[0]);
        }
        
        gl2.commitShaderAttributes();
#endif
      
        if(!crntElements)
            return;
        
#ifdef DRAW_2D_WITH_INDEXES
        CHECK_GL_ERROR(glDrawElements(crntElements->type, (GLsizei)getIndexesCount(), GL_UNSIGNED_SHORT, crntElements->indexes_ptr));
#else
        CHECK_GL_ERROR(glDrawArrays(crntElements->type,0,(GLsizei)getIndexesCount()));
#endif
        
        data_submitted += vertex3d_size * vertexes3d_size;
        data_submitted += vertex_size * vertexes_size;
        data_submitted += sizeof(float) * tex2coords_size;
        
        vertexes_size = 0;
        vertexes3d_size = 0;
        tex2coords_size = 0;
        
        
        shadowVIndex = 0;
        
        primitivesAmount = 0;
        
        if (data_submitted>workarounds_set.flush_data_submitted_limit) {
            if (workarounds_set.flush_data) {
                CHECK_GL_ERROR(glFlush());
            }
            data_submitted = 0;
        }
        
    }
    
    size_t getIndexesCount() const {
        return primitivesAmount * crntElements->indexes_per_element;
    }
    
    void BeginDrawText() {
        
        shadowVIndex = vertexes_size;
        
    }
    
    void EndDrawText() {
        if ( shadowDraw ) {
            /// make shadow
            size_t textVertices = vertexes_size - shadowVIndex;
            if ( vertexes_size + textVertices > MAX_VERTICES ) flush();
            vertexes_size+=textVertices;
            vertex* from = &vertexes[shadowVIndex];
            vertex* to = &vertexes[shadowVIndex+textVertices];
            GLubyte sColor[4] = {
                GLubyte(shadowColor.r*shadowColor.a*255),
                GLubyte(shadowColor.g*shadowColor.a*255),
                GLubyte(shadowColor.b*shadowColor.a*255),
                GLubyte(shadowColor.a*255)};
            for ( size_t i=0;i<textVertices;i++ ) {
                *to = *from;
                from->color[0]=sColor[0];
                from->color[1]=sColor[1];
                from->color[2]=sColor[2];
                from->color[3]=sColor[3];
                from->x+=shadowOffset.cx;
                from->y+=shadowOffset.cy;
                ++from;++to;
            }
            primitivesAmount+=(textVertices/4)*2;
        }
    }
    
    /// enable/disable blending
    void SetBlendEnabled( bool b )  {
        if ( b!=blendEnabled ) {
            flush();
            if (b) {
                CHECK_GL_ERROR(glEnable(GL_BLEND));
            } else 
                CHECK_GL_ERROR(glDisable(GL_BLEND));
            blendEnabled = b;
        } 
    }
    
    void setBlendType( surf_blend_type value )  {
        SetBlendEnabled(value != surf_blend_disabled);
        if (value == crnt_blend_type)
            return;
        flush();
        
        GLenum sfactor, dfactor;
        
        switch(value)
        {
            case surf_blend_alpha:
                sfactor = GL_SRC_ALPHA;
                dfactor = GL_ONE_MINUS_SRC_ALPHA;
                break;
                
            case surf_blend_alpha_additive:
                sfactor = GL_SRC_ALPHA;
                dfactor = GL_ONE;
                break;
                
            case surf_blend_multiply:
                sfactor = GL_DST_COLOR;
                dfactor = GL_ONE_MINUS_SRC_ALPHA;
                break;
            case surf_blend_screen:
                sfactor = GL_ONE;
                dfactor = GL_ONE_MINUS_SRC_COLOR;
                break;
            case surf_blend_additive:
                sfactor = GL_ONE;
                dfactor = GL_ONE;
                break;
            default:    // surf_blend_premultiplied
                sfactor = GL_ONE;
                dfactor = GL_ONE_MINUS_SRC_ALPHA;
                break;
        }

        CHECK_GL_ERROR(glBlendFunc(sfactor, dfactor));
        crnt_blend_type = value;
    }
    
    /// set current texture
    void SetTexture( const surf_gl_texture_ptr& texure, bool font, bool premultiplied = true) {
        set_texure_native(texure ? texure->get_id() : 0,font,premultiplied);
    }
    void set_texure_native(GLint tex_id, bool font, bool premultiplied ) {
        bool rebind = false;
        if ( crntTexture!=tex_id  ) {
            flush();
#ifndef SQC_OPENGL_ES2
            if ( tex_id == 0 ) {
                CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, 0));
                CHECK_GL_ERROR(glDisable(GL_TEXTURE_2D));
            } else {
                if (crntTexture==0) CHECK_GL_ERROR(glEnable(GL_TEXTURE_2D));
                CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, texture));
            }
#else
            CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, tex_id));
            gl2.texture = tex_id!=0;
            rebind = (crntTexture !=0 ) != gl2.texture;
#endif
            crntTexture = tex_id;
        }
        if ( font != crntTextureFont ) {
#ifndef SQC_OPENGL_ES2
            if ( font ) {
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE));
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB,GL_SRC_COLOR));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB,GL_SRC_ALPHA));
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC0_ALPHA,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND0_ALPHA,GL_SRC_ALPHA));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC1_ALPHA,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND1_ALPHA,GL_SRC_ALPHA));
            } else {
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE));
            }
#else
            rebind = true;            
#endif
            crntTextureFont = font;
        }
        if (rebind && inFrame) {
#ifdef SQC_OPENGL_ES2
            if (font) {
                SetNoBrush();
                gl2.bindFont();
            } else {
                gl2.bindBasic();
            }
#endif
        }
        if (crntPremultiplied != premultiplied)
        {
            CHECK_GL_ERROR(glBlendFunc(premultiplied ? GL_ONE : GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
            crntPremultiplied = premultiplied;
            crnt_blend_type = crntPremultiplied ? surf_blend_premultiplied : surf_blend_alpha;
        }
     }
    
    /// amount of texture slots 
    static size_t GetMaxTextureUnits() {
        static GLint count = 0;
        if ( count == 0 ) {
#ifndef SQC_OPENGL_ES2
            CHECK_GL_ERROR(glGetIntegerv( GL_MAX_TEXTURE_UNITS, &count ));
#else
            CHECK_GL_ERROR(glGetIntegerv( GL_MAX_TEXTURE_IMAGE_UNITS, &count ));
#endif
        }
        return count;
    }
    
    void SetBrushMode( surf_brush_mode mode ) {
        brushMode = mode;
#ifndef SQC_OPENGL_ES2
        /// texture slot 0: mask texture (mask)
        /// texture slot 1: brush texture (brush)
        switch (mode ) {
            case surf_brush_mode_mask_alpha:
                /// RGB(dst) = RGB(brush)*A(mask) /// premul
                /// A(dst) = A(mask)*A(brush)
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB,GL_SRC_ALPHA));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB,GL_SRC_COLOR));
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC0_ALPHA,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND0_ALPHA,GL_SRC_ALPHA));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC1_ALPHA,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND1_ALPHA,GL_SRC_ALPHA));
                break;
                
            case surf_brush_mode_mask_inv_alpha:
                /// RGB(dst) = RGB(brush)*A(inv_mask) /// premul
                /// A(dst) = A(inv_mask)*A(brush)
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB,GL_ONE_MINUS_SRC_ALPHA));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB,GL_SRC_COLOR));
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC0_ALPHA,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND0_ALPHA,GL_ONE_MINUS_SRC_ALPHA));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC1_ALPHA,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND1_ALPHA,GL_SRC_ALPHA));
                break;

                
            case surf_brush_mode_multiply:
                /// RGB(dst) = RGB(brush)*RGB(mask) /// premul needed ???
                /// A(dst) = A(mask)*A(brush)
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB,GL_SRC_COLOR));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB,GL_SRC_COLOR));
			
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC0_ALPHA,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND0_ALPHA,GL_SRC_ALPHA));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC1_ALPHA,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND1_ALPHA,GL_SRC_ALPHA));
                break;
                
            case surf_brush_mode_additive:
                /// RGB(dst) = RGB(brush)+RGB(mask) /// premul needed ???
                /// A(dst) = A(mask)*A(brush)
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_ADD));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB,GL_SRC_COLOR));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB,GL_SRC_COLOR));
				
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC0_ALPHA,GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND0_ALPHA,GL_SRC_ALPHA));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_SRC1_ALPHA,GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV,GL_OPERAND1_ALPHA,GL_SRC_ALPHA));
                break;
                
            case surf_brush_mode_overlay:
                /// By design, RGB(dst) = R(cur) < 0.5 ? 2 * RGB(cur) * RGB(brush) :
                /// (1 - 2 * (1 - R(cur)) * (1 - RGB(brush)))
                /// A(dst) = A(src)
                /// This effect requires specially modified mask texture
          
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_PREVIOUS));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR));
                
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_ALPHA, GL_TEXTURE));
                CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA));
                break;
                
            default:
                    sstl_assert( false && "unknown brush blend mode" );
                    break;
        };
#else
#endif
    }
    
    void SetTextureUnit(const surf_gl_texture_ptr& texture, GLuint unit) {
        sstl_assert(unit<=(MAX_TEXTURE_UNITS - 1));
        GLint tex = texture ? texture->get_id() : 0;
        if (unit==0) {
            SetTexture(texture, false);
        } else if (crntTextureUnits[unit-1]!=tex) {
            crntTextureUnits[unit-1]=tex;
            flush();
            CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE0+unit));
            CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, tex));
#ifndef SQC_OPENGL_ES2
            if (tex) {
                CHECK_GL_ERROR(glEnable(GL_TEXTURE_2D));
            } else {
                CHECK_GL_ERROR(glDisable(GL_TEXTURE_2D));
            }
#else
#endif
            CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE0));
        }

    }
    
    void SetBrushMode(const GLfloat* coordinates, const surf_gl_texture_ptr& tex, surf_brush_mode mode , bool npot)  {
        GLint texture_id = tex ? tex->get_id() : 0;
        if (!drawWithBrush || (brushMode!=mode) || (texture_id!=brushTexture)) {
            flush();
        }
    
        if (texture_id!=brushTexture || !drawWithBrush) {
            SetTextureUnit(tex, 1);
#ifndef SQC_OPENGL_ES2
            CHECK_GL_ERROR(glEnable(GL_TEXTURE_2D));
            CHECK_GL_ERROR(glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE));
            if (!drawWithBrush) {
                CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE1));
                CHECK_GL_ERROR(glEnableClientState(GL_TEXTURE_COORD_ARRAY));
                CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE0));
            }
#else
#endif
            bool need_tiling = !npot;
            if (npot) {
                for (size_t i =0 ;i<8;++i) {
                    if (coordinates[i]>1.0f) {
                        need_tiling = true;
                        break;
                    }
                }
            }
            if (need_tiling) {
                if (npot) {
                    //surf_error() << "npot texture " << texture_id << " need tiling for use as brush";
                } else {
                    CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT));
                    CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT));
                }
            }

            brushTexture = texture_id;
        }
//if (brushMode!=mode) <- из за этой проверки не подхватывалась кисть в milk_mask_widget при двух виджетах чилдах рядом
{
#ifndef SQC_OPENGL_ES2
            CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE1));
            CHECK_GL_ERROR(SetBrushMode(mode));
            CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE0));
#else
            gl2.bindBrush(mode);
            brushMode = mode;
#endif

}
        
        for (size_t i=0;i<8;++i) {
            tex2coords[tex2coords_size++]=coordinates[i];
        }
        drawWithBrush = true;
        brushDrawed = false;
    }
    
    void SetNoBrush()  {
        if (drawWithBrush) {
            flush();
            CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE1));
            CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, 0));
            crntTextureUnits[0]=0;
#ifndef SQC_OPENGL_ES2
            CHECK_GL_ERROR(glDisable(GL_TEXTURE_2D));
#endif
            CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE0));
#ifndef SQC_OPENGL_ES2
            CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE1));
            CHECK_GL_ERROR(glDisableClientState(GL_TEXTURE_COORD_ARRAY));
            CHECK_GL_ERROR(glClientActiveTexture(GL_TEXTURE0));
#else
            gl2.bindBasic();
#endif
            drawWithBrush = false;
            brushMode = surf_brush_mode_unknown;
            brushTexture = 0;
        }
    }
    
    void set_color( const surf_color& c ) override {
        SetColor(c.r,c.g,c.b,c.a);
    }

    void push_color( ) override {
        prevColor[0]=crntColor[0];
        prevColor[1]=crntColor[1];
        prevColor[2]=crntColor[2];
        prevColor[3]=crntColor[3];
    }
                
    void pop_color( ) override {
        crntColor[0]=prevColor[0];
        crntColor[1]=prevColor[1];
        crntColor[2]=prevColor[2];
        crntColor[3]=prevColor[3];
    }
    
    void SetColor( GLfloat r, GLfloat g, GLfloat b, GLfloat a ) {
        if(r > 1.0)
            r = 1.0;
        if(g > 1.0)
            g = 1.0;
        if(b > 1.0)
            b = 1.0;
        if(a > 1.0)
            a = 1.0;
        crntColor[0] = r*a*255.0f;
        crntColor[1] = g*a*255.0f;
        crntColor[2] = b*a*255.0f;
        crntColor[3] = a*255.0f;
    }
    
    void SetAlphaTest( bool enabled, float value ) {
        if ( alphatestEnabled != enabled || value != alphatestValue ) {
            flush();
            alphatestEnabled = enabled;
            alphatestValue = value;
#ifndef SQC_OPENGL_ES2
            if ( enabled ) {
                CHECK_GL_ERROR(glEnable(GL_ALPHA_TEST));
                CHECK_GL_ERROR(glAlphaFunc(GL_GREATER, value));
            } else {
                CHECK_GL_ERROR(glDisable(GL_ALPHA_TEST));
            }
#else
            if (m_alpha_func) {
                if (enabled) {
                    CHECK_GL_ERROR(glEnable(m_alpha_test_enable));
                    CHECK_GL_ERROR(m_alpha_func(GL_GREATER,alphatestValue));
                } else {
                    CHECK_GL_ERROR(glDisable(m_alpha_test_enable));
                }
            } else {
                gl2.SetAlphaTest(alphatestEnabled,alphatestValue);
            }
#endif
//            if (alphatestEnabled && blendEnabled) {
//                CHECK_GL_ERROR(glDisable(GL_BLEND));
//            } else if (!alphatestEnabled && blendEnabled) {
//                CHECK_GL_ERROR(glEnable(GL_BLEND));
//            }
        }
        //SetBlendEnabled(blendEnabled);
    }
    
    void set_clip_rect( bool enabled, const surf_nrect& rect ) override {
        if ( enabled!=crntClipEnabled || crntClipRect!=rect ) {
            flush();
            crntClipRect = rect;
            crntClipEnabled = enabled;
            if ( enabled ) {
                CHECK_GL_ERROR(glEnable(GL_SCISSOR_TEST));
                CHECK_GL_ERROR(glScissor(rect.x, rect.y, rect.cx, rect.cy));
            } else {
                CHECK_GL_ERROR(glScissor(0,0,windowSize.cx,windowSize.cy));
                CHECK_GL_ERROR(glDisable(GL_SCISSOR_TEST));
            }
        }
    }
    
    void SetTransform( const surf_transform& tr ) {
        crnt_transform = tr;
    }
    
    const surf_transform& GetTransform() const {
        return crnt_transform;
    }
    
    inline void beginPrimitives( element_def* pr ) {
        if ( crntElements!=pr ) {
            flush();
            crntElements = pr;
        }
        setIBuffer(crntElements->iBuffer);
    }
    
    void endShadow() {
        if (shadowDraw) {
            flush();
        }
        shadowDraw = false;
    }
                
    void beginShadow( const surf_color& clr, const surf_size& offset) {
        SetNoBrush();
        if (!shadowDraw) {
            flush();
        }
        shadowColor = clr;
        crnt_transform.transform_notranslate(offset.cx, offset.cy, shadowOffset.cx, shadowOffset.cy);
        shadowDraw = true;
    }

    void push_shadow() override
    {
        prevShadow = shadowInfo(shadowDraw, shadowColor, shadowOffset);
    }
    void pop_shadow() override
    {
        if(prevShadow.draw)
        {
            SetNoBrush();
            if (!shadowDraw) {
                flush();
            }
            
            shadowColor = prevShadow.color;
            shadowOffset = prevShadow.offset;
            shadowDraw = true;
        }
        else
        {
            if (shadowDraw) {
                flush();
            }
            shadowDraw = false;
        }
    }
    
    void AddQuad(size_t ) {
        primitivesAmount+=2;
    }
    
#define COPY_COLOR vtx->color[0]=crntColor[0]; \
    vtx->color[1]=crntColor[1]; \
    vtx->color[2]=crntColor[2]; \
    vtx->color[3]=crntColor[3] 
    
#define VERTEX(func,i)\
    crnt_transform.func(v[i*2],v[i*2+1],vtx->x,vtx->y);\
    vtx->tx = t[i*2];\
    vtx->ty = t[i*2+1];\
    COPY_COLOR;\
    ++vtx;
    
#ifdef __GNUC__
#define likely(x) __builtin_expect((x),1)    
#else
#define likely(x) x
#endif
    
    void DrawQuad( const GLfloat* t, const GLfloat* v ) {
        endShadow();
        if (drawWithBrush && brushDrawed) SetNoBrush();
        beginPrimitives( &elementsQuads );
        if ( vertexes_size + QUAD_VERTEXES > MAX_VERTICES ) flush();
        const size_t indx = vertexes_size;
        vertexes_size += QUAD_VERTEXES;

        vertex* vtx = &(vertexes[indx]);
        if ( likely( !crnt_transform.is_complex() ) ) {
            VERTEX(transform_nc,0)
            VERTEX(transform_nc,1)
            VERTEX(transform_nc,2)
            DUBLICATE_VERTEXES
            VERTEX(transform_nc,3)
        } else {
            VERTEX(transform,0)
            VERTEX(transform,1)
            VERTEX(transform,2)
            DUBLICATE_VERTEXES
            VERTEX(transform,3)
        }
        if (drawWithBrush) brushDrawed = true;
        AddQuad(indx);
    }

#undef VERTEX
    
    void DrawQuad(const GLfloat* t, const GLfloat* v,const surf_image_corners_color& colors) {
        endShadow();
        if (drawWithBrush && brushDrawed) SetNoBrush();
        beginPrimitives( &elementsQuads );
        if ( vertexes_size + QUAD_VERTEXES > MAX_VERTICES ) flush();
        size_t indx = vertexes_size;
        vertexes_size += QUAD_VERTEXES;
        
#define VERTEX(i)\
    {crnt_transform.transform(v[i*2],v[i*2+1],vtx->x,vtx->y);\
    vtx->tx = t[i*2];\
    vtx->ty = t[i*2+1];\
    const float premul = colors[i].a;\
    vtx->color[0]=colors[i].r*crntColor[0]*premul;\
    vtx->color[1]=colors[i].g*crntColor[1]*premul;\
    vtx->color[2]=colors[i].b*crntColor[2]*premul;\
    vtx->color[3]=crntColor[3]*premul;}\
    ++vtx;\
        
        vertex* vtx = &(vertexes[indx]);
        VERTEX(0)
        VERTEX(1)
        VERTEX(2)
        DUBLICATE_VERTEXES
        VERTEX(3)
        
#undef VERTEX
        
        if (drawWithBrush) brushDrawed = true;
        AddQuad(indx);
    }

    void DrawQuad_nc( GLfloat x, GLfloat y,GLfloat w, GLfloat h, GLfloat tx, GLfloat ty, GLfloat tw, GLfloat th ) {
        SetNoBrush();
        beginPrimitives( &elementsQuads );
        if ( shadowDraw ) {
            if ( vertexes_size*2 + QUAD_VERTEXES*2 > MAX_VERTICES ) {
                EndDrawText();
                BeginDrawText();
                flush();
            }
        }
        if ( vertexes_size + QUAD_VERTEXES > MAX_VERTICES ) {
            flush();
        }
        size_t indx = vertexes_size;
        vertexes_size+=QUAD_VERTEXES;
        vertex* vtx = &vertexes[indx];
        crnt_transform.transform_nc(x,y,vtx->x,vtx->y);         /// tl
        vtx->tx=tx;vtx->ty=ty+th;
        COPY_COLOR;
        ++vtx;
        crnt_transform.transform_nc(x+w,y,vtx->x,vtx->y);       /// tr
        vtx->tx=tx+tw;vtx->ty=ty+th;
        COPY_COLOR;
        ++vtx;
        crnt_transform.transform_nc(x,y+h,vtx->x,vtx->y);      /// bl
        vtx->tx=tx;vtx->ty=ty;
        COPY_COLOR;
        ++vtx;
        DUBLICATE_VERTEXES
        crnt_transform.transform_nc(x+w,y+h,vtx->x,vtx->y);     /// br
        vtx->tx=tx+tw;vtx->ty=ty;
        COPY_COLOR;
        ++vtx;
        AddQuad(indx);
    }
    
    void set_src_color_to_byte_color(unsigned char* dest_color, const surf_color& color)
    {
        dest_color[0] = color.r * color.a * 255.0f;
        dest_color[1] = color.g * color.a * 255.0f;
        dest_color[2] = color.b * color.a * 255.0f;
        dest_color[3] = color.a * color.a * 255.0f;
    }
    
    void DrawQuad_nc_gradient( GLfloat x, GLfloat y,GLfloat w, GLfloat h, GLfloat tx, GLfloat ty, GLfloat tw, GLfloat th,
                              const surf_color& up_color, const surf_color& down_color)
    {
        SetNoBrush();
        beginPrimitives( &elementsQuads );
        if ( shadowDraw ) {
            if ( vertexes_size*2 + QUAD_VERTEXES*2 > MAX_VERTICES ) {
                EndDrawText();
                BeginDrawText();
                flush();
            }
        }
        if ( vertexes_size + QUAD_VERTEXES > MAX_VERTICES ) {
            flush();
        }
        size_t indx = vertexes_size;
        vertexes_size+=QUAD_VERTEXES;
        vertex* vtx = &vertexes[indx];
        crnt_transform.transform_nc(x,y,vtx->x,vtx->y);         /// tl
        vtx->tx=tx;vtx->ty=ty+th;
        set_src_color_to_byte_color(vtx->color, down_color);
        ++vtx;
        crnt_transform.transform_nc(x+w,y,vtx->x,vtx->y);       /// tr
        vtx->tx=tx+tw;vtx->ty=ty+th;
        set_src_color_to_byte_color(vtx->color, down_color);
        ++vtx;
        crnt_transform.transform_nc(x,y+h,vtx->x,vtx->y);      /// bl
        vtx->tx=tx;vtx->ty=ty;
        set_src_color_to_byte_color(vtx->color, up_color);
        ++vtx;
        DUBLICATE_VERTEXES
        crnt_transform.transform_nc(x+w,y+h,vtx->x,vtx->y);     /// br
        vtx->tx=tx+tw;vtx->ty=ty;
        set_src_color_to_byte_color(vtx->color, up_color);
        ++vtx;
        AddQuad(indx);
    }
    
    void DrawQuad( GLfloat x, GLfloat y,GLfloat w, GLfloat h, GLfloat tx, GLfloat ty, GLfloat tw, GLfloat th ) {
        SetNoBrush();
        beginPrimitives( &elementsQuads );
        if ( shadowDraw ) {
            if ( vertexes_size*2 + QUAD_VERTEXES*2 > MAX_VERTICES ) {
                EndDrawText();
                BeginDrawText();
                flush();
            }
        }
        if ( vertexes_size + QUAD_VERTEXES > MAX_VERTICES ) {
            flush();
        }
        size_t indx = vertexes_size;
        vertexes_size+=QUAD_VERTEXES;
        vertex* vtx = &vertexes[indx];
        crnt_transform.transform(x,y,vtx->x,vtx->y);         /// tl
        vtx->tx=tx;vtx->ty=ty+th;
        COPY_COLOR;
        ++vtx;
        crnt_transform.transform(x+w,y,vtx->x,vtx->y);       /// tr
        vtx->tx=tx+tw;vtx->ty=ty+th;
        COPY_COLOR;
        ++vtx;
        crnt_transform.transform(x,y+h,vtx->x,vtx->y);      /// bl
        vtx->tx=tx;vtx->ty=ty;
        COPY_COLOR;
        ++vtx;
        DUBLICATE_VERTEXES
        crnt_transform.transform(x+w,y+h,vtx->x,vtx->y);     /// br
        vtx->tx=tx+tw;vtx->ty=ty;
        COPY_COLOR;
        ++vtx;
        AddQuad(indx);
    }

    template < class Ctr >
    void DrawLines( const Ctr& begin, const Ctr& end ) {
        size_t amount = std::distance(begin,end);
        if (!amount) return;

        if ( vertexes_size + amount > MAX_VERTICES ) flush();
        size_t indx = vertexes_size;
        vertexes_size+=amount;
        vertex* vtx = &vertexes[indx];
        for( Ctr i = begin; i != end; ++i ) {
            crnt_transform.transform(i->x,i->y,vtx->x,vtx->y);
            COPY_COLOR;
            ++vtx;
        }

        primitivesAmount+=amount/2;
    }

    template < class Ctr >
    void DrawLines( const Ctr& points ) {
        endShadow();
        sstl_assert( (points.size() & 1) == 0 );
        SetNoBrush();
        SetTexture(surf_gl_texture_ptr(),false);
        if (vertexes3d_size != 0) flush();
        beginPrimitives( &elementsLines ); /// @todo
        typename Ctr::const_iterator begin = points.begin();
        typename Ctr::const_iterator end = points.end();
        while (begin!=end) {
            size_t dist = std::distance(begin,end);
            size_t batch = dist > MAX_VERTICES ? MAX_VERTICES : dist;
            typename Ctr::const_iterator xend = begin;
            std::advance(xend,batch);
            this->DrawLines(begin,xend);
            begin = xend;
        }
    }

    void DrawLines( const std::vector<surf_vector3>::const_iterator& begin, const std::vector<surf_vector3>::const_iterator& end ) {
        size_t amount = std::distance(begin,end);
        if (!amount) return;

        if ( vertexes3d_size + amount > MAX_VERTICES ) flush();
        size_t indx = vertexes3d_size;
        vertexes3d_size+=amount;
        vertex3d* vtx = &vertexes3d[indx];
        for( std::vector<surf_vector3>::const_iterator i = begin; i != end; ++i ) {
            /// @todo
            crnt_transform.transform(i->x,i->y,vtx->x,vtx->y);
            vtx->z = i->z;
            COPY_COLOR;
            ++vtx;
        }

        primitivesAmount+=amount/2;
    }

    void Draw3dLines( const std::vector<surf_vector3>& points ) {

        endShadow();
        sstl_assert( (points.size() & 1) == 0 );
        SetNoBrush();
        SetTexture(surf_gl_texture_ptr(),false);
        if (vertexes_size!=0) flush();
        beginPrimitives( &elementsLines ); /// @todo
        std::vector<surf_vector3>::const_iterator begin = points.begin();
        std::vector<surf_vector3>::const_iterator end = points.end();
        while (begin!=end) {
            size_t dist = std::distance(begin,end);
            size_t batch = dist > MAX_VERTICES ? MAX_VERTICES : dist;
            std::vector<surf_vector3>::const_iterator xend = begin;
            std::advance(xend,batch);
            this->DrawLines(begin,xend);
            begin = xend;
        }

    }
    void DrawImage3d( const surf_vector3* positions, const surf_point* tex )  {
        endShadow();
        //SetNoBrush();
        if (vertexes_size!=0) flush();
        beginPrimitives( &elementsQuads );
        if ( vertexes3d_size + QUAD_VERTEXES > MAX_VERTICES ) flush();
        size_t indx = vertexes3d_size;
        vertexes3d_size+=QUAD_VERTEXES;
        vertex3d* vtx = &vertexes3d[indx];
        
        
#define VERTEX(i)\
        vtx->x = positions[i].x;\
        vtx->y = positions[i].y;\
        vtx->z = positions[i].z;\
        vtx->tx = tex[i].x;\
        vtx->ty = tex[i].y;\
        COPY_COLOR;\
        ++vtx;\

        VERTEX(0)
        VERTEX(1)
        VERTEX(2)
        DUBLICATE_VERTEXES
        VERTEX(3)
        
#undef VERTEX
        if (drawWithBrush) brushDrawed = true;
        AddQuad(indx);
    }
    
    void DrawRect( const surf_point& pos, const surf_size& size, const surf_color& clr ) {
        endShadow();
        SetNoBrush();
        SetTexture(surf_gl_texture_ptr(),false);
        beginPrimitives( &elementsLines );
        if ( vertexes_size + 4*2 > MAX_VERTICES ) flush();
        size_t indx = vertexes_size;
        vertexes_size+=4*2;
        vertex* vtx = &vertexes[indx];
        surf_point pts[] = { pos, pos+surf_point(size.cx,0), pos+surf_point(size.cx,size.cy), pos+surf_point(0,size.cy) };
        GLbyte crntColor[] = {
            GLbyte(clr.r * clr.a * 255),
            GLbyte(clr.g * clr.a * 255),
            GLbyte(clr.b * clr.a * 255),
            GLbyte(clr.a * 255) };
        static size_t indices_v[] = {0,1,1,2,2,3,3,0};
        for( size_t i=0;i<sizeof(indices_v)/sizeof(indices_v[0]);++i ) {
            crnt_transform.transform(pts[indices_v[i]].x,pts[indices_v[i]].y,vtx->x,vtx->y);
            COPY_COLOR;
            ++vtx;
        }
        primitivesAmount+=4;
    }
            
#if defined(SURF_ANDROID_TEXTURES_WORKAROUND) || defined(SURF_DEBUG_TEXTURES)
    std::set<GLuint>    registered_textures;
#endif
    
    GLuint register_texture_id( GLuint texture_id ) {
#if defined(SURF_ANDROID_TEXTURES_WORKAROUND) || defined(SURF_DEBUG_TEXTURES)
        
        if ( texture_id == 0 ) {
            sstl_assert( false && "register 0 texture ");
        }
        
        std::set<GLuint>::iterator it = registered_textures.find(texture_id);
        if ( it!=registered_textures.end() ) {
            surf_error() << "HALT: try to register already registered texture: " << texture_id;
#ifdef SURF_ANDROID_TEXTURES_WORKAROUND
            size_t attempts_amount = 30;
            while (attempts_amount) {
                GLuint new_texture_id = 0;
                CHECK_GL_ERROR(glGenTextures(1, &new_texture_id));
                it = registered_textures.find(new_texture_id);
                if (it==registered_textures.end()) {
                    texture_id = new_texture_id;
                    break;
                }
                --attempts_amount;
            }
            if (it!=registered_textures.end()) {
                surf_error() << "HALT: try regenerate texture id failed: " << texture_id;
                sstl_assert( false && "try regenerate texture id failed" );
            }
#endif
        }
        registered_textures.insert(texture_id);
#endif
        return texture_id;
    }
    
    void unregister_texture_id( GLuint texture_id ) {
        (void)texture_id;
#if defined(SURF_ANDROID_TEXTURES_WORKAROUND) || defined(SURF_DEBUG_TEXTURES)
        std::set<GLuint>::iterator it = registered_textures.find(texture_id);
        if (it!=registered_textures.end()) {
            registered_textures.erase(it);
        } else {
            surf_error() << "HALT: unregister " << texture_id << " not registered texture";
            sstl_assert( false && "not registered texture");
        }
#endif
    }
    
    void check_all_textures_unregistered() {
#if defined(SURF_ANDROID_TEXTURES_WORKAROUND) || defined(SURF_DEBUG_TEXTURES)
        if (!registered_textures.empty()) {
            surf_error() << "HALT: not all textures unregistered : " << registered_textures.size();
            registered_textures.clear();
        }
#endif
    }
    
    surf_gl_texture_ptr GenerateTexture( surf_pixel_format fmt ) {
        //sstl_assert_if_no_main_thread();
        init();
        flush();
        
        surf_gl_texture_ptr tex;
        
		if (fmt == surf_pixel_format_rgba8_direct)
        {
            tex = create_gl_direct_texture();
            if (!tex) {
                fmt = surf_pixel_format_rgba8;
            }
        }

        // try to create texture using plain opengl
        // (pixel format will be set later in surf_gl_texture::allocate() or surf_gl_texture::update())
            
        if (!tex) {
            tex.reset(new surf_gl_texture(fmt));
        }
        
        if (tex)
        {
            GLuint texture_id = 0;
            texture_id = tex->get_id();
            
            texture_id = register_texture_id( texture_id );
            if (texture_id == 0)
                return surf_gl_texture_ptr();
            
#ifdef DEBUG_TEX_MEMORY
            ++real_textures_count;
#endif
                
            SetTexture(tex, false);

            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR ));
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR ));
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE ));
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE ));

#ifndef SQC_OPENGL_ES2
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_FALSE ));
#endif
                
#if defined(__APPLE__) && defined(GL_TEXTURE_MAX_LEVEL_APPLE)
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL_APPLE, 0 ));
#endif
        }

        return tex;
    }

    void ReleaseTexture( surf_gl_texture_ptr &tex ) {
        if (!tex) return;
        if (crntTexture == tex->get_id()) {
            SetTexture(surf_gl_texture_ptr(), false);
        }
        for (size_t i=0;i<(MAX_TEXTURE_UNITS - 1);++i) {
            if (crntTextureUnits[i]==tex->get_id()) {
                SetTextureUnit(surf_gl_texture_ptr(), (GLuint)(i+1));
            }
        }
        
        //sstl_assert_if_no_main_thread();
        unregister_texture_id( tex->get_id() );
#ifdef DEBUG_TEX_MEMORY
        --real_textures_count;
#endif
        tex.reset();
    }
 
    void DrawDebugText()  {
        sstl_assert(!need_initialize);
        endShadow();
        {
            if (!debug_texture)
            {
                debug_texture = GenerateTexture(surf_pixel_format_rgba8);
                
                if (!debug_texture) return;
                
                SetTexture(debug_texture, false);
                
                CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST ));
                CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST ));
                
                debug_texture->allocate(lucida_console_regular_8_width, lucida_console_regular_8_height,
                                      (unsigned char*) lucida_console_regular_8_data);
            }
            SetTexture(debug_texture, false);
        }
    }
    
    void finish() {
        surf_info() << "[ES2] Finish";
        // cause https://developer.apple.com/library/content/qa/qa1766/_index.html
        CHECK_GL_ERROR( glFinish() );
    }
    void deinit() {
        surf_info() << "[GL] Deinit";
        need_initialize = true;
        
        ReleaseTexture(debug_texture);

        
        if (elementsLines.iBuffer) {
            deleteIBuffer(elementsLines.iBuffer);
            elementsLines.iBuffer = 0;
        }
        if (elementsQuads.iBuffer) {
            deleteIBuffer(elementsQuads.iBuffer);
            elementsQuads.iBuffer = 0;
        }
        if (elementsTriangles.iBuffer) {
            deleteIBuffer(elementsTriangles.iBuffer);
            elementsQuads.iBuffer = 0;
        }
        
        delete[] elementsLines.indexes_ptr;
        elementsLines.indexes_ptr = 0;
        
        delete[] elementsQuads.indexes_ptr;
        elementsQuads.indexes_ptr = 0;

        delete[] elementsTriangles.indexes_ptr;
        elementsTriangles.indexes_ptr = 0;
        
#ifdef SQC_OPENGL_ES2
        gl2.deinit();
#endif
        check_all_textures_unregistered();
    }
    
    
     

    
#ifdef DEBUG_TEX_MEMORY
    surf::surf_dword    real_textures_mem_usage;
    surf::surf_dword    real_textures_count;
    
    surf::surf_string print_usage() {
        std::stringstream ss;
        ss << "tex_mem: ";
        if ( real_textures_mem_usage > 1024 * 1024 ) {
            ss << real_textures_mem_usage / (1024*1024) << "Mb";
        } else if ( real_textures_mem_usage > 1024  ) {
            ss << real_textures_mem_usage / (1024) << "Kb";
        } else {
            ss << real_textures_mem_usage  << "b";
        }
        ss << " in " << real_textures_count << " textures";
        return ss.str();
    }
    void release_texture( surf::surf_dword size ) {
        if (real_textures_mem_usage>=size) {
            real_textures_mem_usage-=size;
        }
    }
    void allocate_texture( surf::surf_dword size ) {
        real_textures_mem_usage+=size;
        surf_verbose() << print_usage();
    }
#endif

    surf_string get_real_memory_usage() {
#ifdef DEBUG_TEX_MEMORY
        return print_usage();
#else
        return "";
#endif
    }
    
    
    void setVBuffer(GLuint b) {
        if (b!=vBuffer) {
            flush();

            vBuffer = b;
            //surf_verbose() << "VAO: set vbuffer:" << vBuffer;
            CHECK_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, vBuffer));
            
#ifdef SQC_OPENGL_ES2
            gl2.resetShaderAttributesAdresses();
#endif
        }
    }
    
    void setIBuffer(GLuint b) {
        if (b!=iBuffer) {
            flush();
            iBuffer = b;
            //surf_verbose() << "VAO: set ibuffer:" << iBuffer;
            CHECK_GL_ERROR(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,iBuffer));
        }
    }
    
    GLuint genVBuffer() {
        GLuint buff = 0;
        glGenBuffers(1, &buff);
        setVBuffer(buff);
        return buff;
    }
    
    GLuint genIBuffer() {
        GLuint buff = 0;
        glGenBuffers(1, &buff);
        setIBuffer(buff);
        return buff;
    }
    
    void deleteVBuffer(GLuint b) {
        if (vBuffer == b) {
            setVBuffer(0);
        }
        glDeleteBuffers(1, &b);
    }
    
    void deleteIBuffer(GLuint b) {
        if (iBuffer == b) {
            setIBuffer(0);
        }
        glDeleteBuffers(1, &b);
    }
    
    void setProgram(const surf_shader_program_ptr& custom) {
#ifdef SQC_OPENGL_ES2
        if (gl2.custom!=custom)
            flush();
        if (drawWithBrush && custom && brushDrawed)
            SetNoBrush();
        gl2.setCustomProgram(custom);
#endif
    }
#ifdef SQC_OPENGL_ES2    
    surf_matrix4x4 getVPMatrix() {
        return gl2.pMatrix * gl2.vMatrix;
    }
#endif
    void SetPoligonOffset(surf_val factor, surf_val units)
    {
        if(factor != depth_offset_factor || units != depth_offset_units)
        {
            flush();
            if (factor!=0.0f || units!=0.0f) {
                glEnable ( GL_POLYGON_OFFSET_FILL );
                glPolygonOffset ( factor, units );
            } else {
                glDisable( GL_POLYGON_OFFSET_FILL );
            }
            depth_offset_factor = factor;
            depth_offset_units = units;
        }
    }
    void SetDephtTest( bool enable_test, bool enable_write ) {
        if ((m_is_depth_test_enabled == enable_test) &&
            (m_is_depth_write_enabled == enable_write))
            return;
        
        flush();
        if (enable_test) {
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LEQUAL);
        } else {
            glDisable(GL_DEPTH_TEST);
        }
        if (enable_write) {
            glDepthMask(GL_TRUE);
        } else {
            glDepthMask(GL_FALSE);
        }
        m_is_depth_test_enabled = enable_test;
        m_is_depth_write_enabled = enable_write;
    }
                
    void SetStencilTest( bool enable_test ) {
        if (m_is_stencil_test_enabled == enable_test) {
            return;
        }
        
        flush();
        if (enable_test) {
            glEnable(GL_STENCIL_TEST);
        } else {
            glDisable(GL_STENCIL_TEST);
        }
        
        m_is_stencil_test_enabled = enable_test;
    }
    
    void SetFaceCull(bool enable) {
        if (enable!=faceCullEnabled) {
            flush();
            if (enable) {
                glEnable(GL_CULL_FACE);
                glCullFace(GL_BACK);
                glFrontFace(GL_CCW);
            } else {
                glDisable(GL_CULL_FACE);
            }
            faceCullEnabled = enable;
        }
    }
    
    GLenum get_compressed_format( surf_image_info const &image_info ) {
        switch (image_info.compressed) {
#ifndef USE_DESKTOP_OPENGL
            case surf_compressed_texture_PVRTC_2:
                if (image_info.format == surf_pixel_format_rgb8)
                    return GL_COMPRESSED_RGB_PVRTC_2BPPV1_IMG;
                else if (image_info.format == surf_pixel_format_rgba8)
                    return GL_COMPRESSED_RGBA_PVRTC_2BPPV1_IMG;
                else {
                    sstl_assert(false && "unexpected bpp");
                }
                break;
            case surf_compressed_texture_PVRTC_4:
                if (image_info.format == surf_pixel_format_rgb8)
                    return GL_COMPRESSED_RGB_PVRTC_4BPPV1_IMG;
                else if (image_info.format == surf_pixel_format_rgba8)
                    return GL_COMPRESSED_RGBA_PVRTC_4BPPV1_IMG;
                else {
                    sstl_assert(false && "unexpected bpp");
                }
                break;
            case surf_compressed_texture_ETC1:
                if (image_info.format == surf_pixel_format_rgb8)
                    return GL_ETC1_RGB8_OES;
                else {
                    sstl_assert(false && "unexpected bpp");
                }
            case surf_compressed_texture_PVRTC2_2:
                return GL_COMPRESSED_RGBA_PVRTC_2BPPV2_IMG;
                break;
            case surf_compressed_texture_PVRTC2_4:
                return GL_COMPRESSED_RGBA_PVRTC_4BPPV2_IMG;
                break;
            case surf_compressed_texture_ATC_interpolated:
                if (image_info.format == surf_pixel_format_rgba8)
                    return GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD;
                else {
                    sstl_assert(false && "unexpected bpp");
                }
                break;
            case surf_compressed_texture_ATC:
                if (image_info.format == surf_pixel_format_rgb8)
                    return GL_ATC_RGB_AMD;
                else if (image_info.format == surf_pixel_format_rgba8)
                    return GL_ATC_RGBA_EXPLICIT_ALPHA_AMD;
                else {
                    sstl_assert(false && "unexpected bpp");
                }
                break;
#endif
            default:
                sstl_assert(false && "unexpected format");
                break;
        }
        return 0;
    }
    
        
    void markGroupBegin(const char* name) {
        SURF_MARK_GL_GROUP_PUSH(name);
    }
    
    void markGroupEnd(const char* name) {
        SURF_MARK_GL_GROUP_POP();
    }
};
                
extern surf_batching& gl;


END_NAMESPACE_SURF_GL

#endif

#endif
