#include "../surf_config.h"
#if defined(USE_OPENGL_RENDER)

#define SURF_INCLUDED_FROM_SERVER
#include "surf_batching.h"

NAMESPACE_SURF

size_t get_compressed_size(surf_compressed_texture_format format, const surf_nsize& size,surf_pixel_format pixel_format);

END_NAMESPACE_SURF

NAMESPACE_SURF_GL

#if defined(SURF_HAVE_EGL) && defined(SURF_DEBUG_TEXTURES)
EGLContext g_egl_main_context = 0;
#endif


void convert_to_gl_format(GLenum &format, GLenum &type, surf_pixel_format surf_format)
{
    switch (surf_format)
    {
        case surf_pixel_format_rgba8:
        case surf_pixel_format_rgba8_direct:
        case surf_pixel_format_rgbx8:
            format = GL_RGBA;
            type = GL_UNSIGNED_BYTE;
            break;
            
            
        case surf_pixel_format_rgb8:
            format = GL_RGB;
            type = GL_UNSIGNED_BYTE;
            break;
            
        case surf_pixel_format_rgba4:
            format = GL_RGBA;
            type = GL_UNSIGNED_SHORT_4_4_4_4;
            break;
            
        case surf_pixel_format_rgb565:
            format = GL_RGB;
            type = GL_UNSIGNED_SHORT_5_6_5;
            break;
            
        case surf_pixel_format_a8:
            format = GL_ALPHA;
            type = GL_UNSIGNED_BYTE;
            break;
            
        default:
            sstl_assert(false && "unknown format" );
            format = 0;
            type = 0;
            return;
    }
}

// ----------------------------------------------------------------------------------------------
// generate texture name (id)

surf_gl_texture::surf_gl_texture(surf_pixel_format fmt) : surf_texture(fmt), m_id(0)
{
#if defined(SURF_HAVE_EGL) && defined(SURF_DEBUG_TEXTURES)
    if (eglGetCurrentContext() != g_egl_main_context) {
        surf_error() << "create texture on non-main context " << (int)eglGetCurrentContext() << " vs " << (int)g_egl_main_context;
        sstl_assert(false);
    }
#endif
    if (get_format() != surf_pixel_format_rgba8_direct) {
        CHECK_GL_ERROR(glGenTextures(1, &m_id));
    }
}

// ----------------------------------------------------------------------------------------------
// release texture id and free its memory

surf_gl_texture::~surf_gl_texture()
{
    if (get_format() != surf_pixel_format_rgba8_direct) {
        CHECK_GL_ERROR(glDeleteTextures(1, &m_id));
    }
}

#ifdef DEBUG_TEX_MEMORY
bool test_memory_availability(GLenum internal_format, int w, int h){
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        surf_error() << "test_memory_availability: error is generated somewhere before";
    }
    GLuint id;
    glGenRenderbuffers(1, &id);
    glBindRenderbuffer(GL_RENDERBUFFER, id);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        surf_error() << "test_memory_availability: bind renderbuffer error " << err;
    }
    glRenderbufferStorage(GL_RENDERBUFFER, internal_format, w, h);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        surf_error() << "test_memory_availability: renderbuffer storage error " << err
                        << " format: " << internal_format << " " << w << " x " << h;
    }
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        surf_error() << "test_memory_availability: bind renderbuffer error " << err;
    }
    glDeleteRenderbuffers(1, &id);
    if (err == GL_OUT_OF_MEMORY)
        return false;
    if (err != GL_NO_ERROR) {
        surf_error() << "test_memory_availability: unknown error " << err;
        return false;
    }
    return true;
}
#endif


void surf_gl_texture::create_compressed(const surf_image_info& info) {
    size_t tex_size = get_compressed_size(info.compressed,info.size,info.format);
    const surf_byte* data = info.get_data();
    
    CHECK_GL_ERROR( glCompressedTexImage2D(GL_TEXTURE_2D, 0,
                                           gl.get_compressed_format(info),
                                           info.size.cx, info.size.cy, 0,
                                           (GLsizei)tex_size, data) );
    m_format = info.format;
    m_raw_size = info.size;
    
    data += tex_size;
    size_t total_size = tex_size;

    
    if (info.has_mips) {
        int mip_level = 0;
        surf_nsize size = info.size;
        
        while (total_size<info.get_data_size()) {
            size.cx /= 2;
            size.cy /= 2;
            if (size.cx<1) size.cx = 1;
            if (size.cy<1) size.cy = 1;
            mip_level += 1;
            size_t mip_size = get_compressed_size(info.compressed,size,info.format);
            CHECK_GL_ERROR( glCompressedTexImage2D(GL_TEXTURE_2D, mip_level,
                                                   gl.get_compressed_format(info),
                                                   size.cx, size.cy, 0,
                                                   (GLsizei)mip_size, data) );
            
            data += mip_size;
            total_size += mip_size;
            if (size.cx == 1 && size.cy == 1)
                break;
        }
        m_have_mips = true;
    }
}


// ----------------------------------------------------------------------------------------------
// allocate texture memory and optionally set its pixels

void surf_gl_texture::allocate(unsigned int w, unsigned int h, const void *data)
{
    
#ifdef SURF_DEBUG_TEXTURES
    surf_info() << "allocate texture : " << m_id << " " << w << "x" << h;
#endif
    CHECK_GL_ERROR(glPixelStorei(GL_UNPACK_ALIGNMENT, 1));
    switch (get_format()) {
        case surf_pixel_format_rgba8:
        case surf_pixel_format_rgbx8:
        case surf_pixel_format_rgba8_direct:
#ifdef DEBUG_TEX_MEMORY
            if (!test_memory_availability(GL_RGBA4, w << 1, h)) {
                surf_error() << "can't allocate texture : " << m_id << "[" << w << " x " << h << "]";
            } else
#endif
            {
                CHECK_GL_ERROR(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data));
            }
            break;
        case surf_pixel_format_rgba4:
#ifdef DEBUG_TEX_MEMORY
            if (!test_memory_availability(GL_RGBA4, w, h)) {
                surf_error() << "can't allocate texture : " << m_id << "[" << w << " x " << h << "]";
            } else
#endif
            {
                CHECK_GL_ERROR(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, data));
            }
            break;
        case surf_pixel_format_rgb8:
#ifdef DEBUG_TEX_MEMORY
            if (!test_memory_availability(GL_RGBA4, w << 1, h)) {
                surf_error() << "can't allocate texture : " << m_id << "[" << w << " x " << h << "]";
            } else
#endif
            {
                CHECK_GL_ERROR(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data));
            }
            break;
        case surf_pixel_format_rgb565:
#ifdef DEBUG_TEX_MEMORY
            if (!test_memory_availability(GL_RGB565, w, h)) {
                surf_error() << "can't allocate texture : " << m_id << "[" << w << " x " << h << "]";
            } else
#endif
            {
                CHECK_GL_ERROR(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, data));
            }
            break;
        case surf_pixel_format_a8:
#ifdef DEBUG_TEX_MEMORY
            if (!test_memory_availability(GL_RGBA4, w >> 1, h)) {
                surf_error() << "can't allocate texture : " << m_id << "[" << w << " x " << h << "]";
            } else
#endif
            {
                CHECK_GL_ERROR(glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, w, h, 0, GL_ALPHA, GL_UNSIGNED_BYTE, data));
            }
            break;
        default:
            sstl_assert(false && "unsupported format");
            return;
            break;
    }

    m_raw_size.cx = w;
    m_raw_size.cy = h;
}

// ----------------------------------------------------------------------------------------------
// update texture pixels at specified position and size

void surf_gl_texture::update(unsigned int x, unsigned int y,
                             unsigned int width, unsigned int height,
                             const void *data)
{
    sstl_assert(m_format!=surf_pixel_format_unknown);
    CHECK_GL_ERROR(glPixelStorei(GL_UNPACK_ALIGNMENT, 1));
    
    if (data == 0) {
        //CHECK_GL_ERROR( glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, x, y, width, height, 0) );
        CHECK_GL_ERROR( glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, x, y, width, height) );
        return;
    }
    switch (m_format) {
        case surf_pixel_format_rgba8:
        case surf_pixel_format_rgbx8:
        case surf_pixel_format_rgba8_direct:
            CHECK_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, data));
            break;
        case surf_pixel_format_rgba4:
            CHECK_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, data ));
            break;
        case surf_pixel_format_rgb8:
            CHECK_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RGB, GL_UNSIGNED_BYTE, data));
            break;
        case surf_pixel_format_rgb565:
            CHECK_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, data));
            break;
        case surf_pixel_format_a8:
            CHECK_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_ALPHA, GL_UNSIGNED_BYTE, data));
            break;
            
        default:
            sstl_assert(false && "unsupported format");
            return;
            break;
    }
}


void surf_gl_texture::set_tile_flags(surf_tile_flags tile) {
    
    CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, tile&tile_flag_vert ? GL_REPEAT : GL_CLAMP_TO_EDGE));
    CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, tile&tile_flag_horz ? GL_REPEAT : GL_CLAMP_TO_EDGE));
}

static inline bool is_mipmap_filtering( surf_gl_image_filtering f ) {
    return int(f) >= int(surf_gl_image_filtering_linear_mipmap_nearest);
}

surf_gl_image_filtering surf_gl_texture::check_filtering( surf_gl_image_filtering f ) {
#ifndef SQC_OPENGL_ES2
    if (is_mipmap_filtering(f)) {
        f = surf_gl_image_filtering_linear;
    }
#else
    if (is_npot() && is_mipmap_filtering(f)) {
        f = surf_gl_image_filtering_linear;
    }
#endif
    return f;
}

void surf_gl_texture::set_filtering( surf_gl_image_filtering filtering ) {
    switch (filtering) {
        case surf_gl_image_filtering_nearest:
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST ));
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST ));
            break;
        case surf_gl_image_filtering_linear:
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR ));
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR ));
            break;
        case surf_gl_image_filtering_linear_mipmap_nearest:
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST ));
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR ));
            break;
        case surf_gl_image_filtering_linear_mipmap_linear:
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR ));
            CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR ));
            break;
            
        default:
            sstl_assert(false && "invalid enum");
            break;
    }
#ifdef SQC_OPENGL_ES2
    if (is_mipmap_filtering(filtering)) {
        
#if defined(__APPLE__) && defined(GL_TEXTURE_MAX_LEVEL_APPLE)
        CHECK_GL_ERROR(glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL_APPLE, 8 ));
#endif
        if (!m_have_mips) {
#ifndef USE_DESKTOP_OPENGL
            //sstl_assert(false && "glGenerateMipmap too slow");
#endif
            //PROFILE_ENTRY_REALTIME("glGenerateMipmap");
            CHECK_GL_ERROR(glGenerateMipmap(GL_TEXTURE_2D));
            m_have_mips = true;
        }
    }
#endif

}

void surf_gl_texture::complete_upload() {
    if (gl.workarounds_set.flush_tex_data) {
        CHECK_GL_ERROR(glFlush());
    }
}

void surf_gl_texture::mark_name( const char* name ) {
    SURF_MARK_GL_OBJECT(GL_TEXTURE, m_id, name );
}

END_NAMESPACE_SURF_GL
// ----------------------------------------------------------------------------------------------

#endif
