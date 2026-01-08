#include "surf_gl_image.h"

#include "../surf_image.h"

NAMESPACE_SURF

surf_gl_image::surf_gl_image( const surf_string& n,  surf_graphics_server* server)
    : render_ctx(0)
    , premultiplied_alpha( true )
    , texture_name( !n.empty() ? n : "empty" )
    , inverted_vertical(false)
    
    , filtering( surf_gl_image_filtering_linear )
    , m_scale(1.0f)
    , m_managed_by_graphics_server(true)
    , m_server(server)
    , m_override_have_alpha(false)
    , m_compression(surf_compressed_texture_none)
{
    sstl_assert(server);
    render_ctx = server->get_render_interface();
    current_tiled = tile_flag_none;
    
    texture_memory = 0;
#ifdef SURF_DEBUG_IMAGES
    m_link_next = m_head_link;
    if (m_head_link) {
        m_head_link->m_link_prev = this;
    }
    m_link_prev = 0;
    m_head_link = this;
#endif
}

surf_gl_image::~surf_gl_image()
{
    clear();
#ifdef SURF_DEBUG_IMAGES
    sstl_assert((m_link_prev || m_link_next || m_head_link==this) && "destroy unlinked image");
    if (m_link_prev) {
        m_link_prev->m_link_next = m_link_next;
    }
    if (m_link_next) {
        m_link_next->m_link_prev = m_link_prev;
    }
    if (m_head_link == this) {
        m_head_link = m_link_next;
    }
#endif
}

void surf_gl_image::bind(int texture_unit)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (texture_unit == 0) {
        
        if (texture) {
            render_ctx->set_texture(texture, false, premultiplied_alpha);
        } else {
            render_ctx->set_texture(surf_texture_ptr(), false, true);
        }
        
        
    } else {
        
        if (texture) {
            render_ctx->set_texture_unit(texture, texture_unit);
        } else {
            render_ctx->set_texture_unit(surf_texture_ptr(), texture_unit);
        }
        
    }
#endif
}

void surf_gl_image::clear()
{
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if( texture )
    {
        if (m_server && managed_by_graphics_server())
            m_server->decrease_image_memory_usage(get_memory());
        if (render_ctx) render_ctx->release_texture( texture );
        else texture.reset();
    }
    texture_memory = 0;
#endif
}

#ifndef SQC_OBJECT_DISABLE_DRAWING
surf_dword surf_gl_image::get_memory() const {
    if (have_mips())
        return texture_memory * 3 / 2;
    return texture_memory;
}
bool surf_gl_image::create( const surf_texture_ptr& texture_ , const surf::surf_nsize& size, surf_val scale )
{
    sstl_assert(!texture);
    texture = texture_;
    
    current_tiled = tile_flag_none;
    
    inverted_vertical = render_ctx && render_ctx->is_need_invert_vertical_target_image();
    texture_size = size;
    
    premultiplied_alpha = true;
    m_scale = scale;
    
    /// reset errors
    
    if (render_ctx) render_ctx->flush();
    
    if (!texture)
        return false;
    
    const surf_nsize& texture_raw_size = texture->get_size();
    texture_memory = texture_raw_size.cx * texture_raw_size.cy * get_format_bytes_per_pixel(texture_->get_format());
    
    
    if (m_server && managed_by_graphics_server())
        m_server->increase_image_memory_usage(get_memory());
    return true;
}
#endif

bool surf_gl_image::precalc_memory( surf_image_info const &image_info,
                    surf_create_image_info const &create_info,
                    surf_nsize& texture_raw_size) {
    if (texture_memory!=0) return true;
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if(!render_ctx)
        return false;
    texture_size = image_info.size;
    int bpp = get_format_bytes_per_pixel(image_info.format);
    
    texture_raw_size = render_ctx->calc_texture_size(texture_size,create_info.allow_npot);
           
    texture_memory = texture_raw_size.cx * texture_raw_size.cy * bpp ;
    
    m_scale = image_info.scale;
#endif
    return true;
}

bool surf_gl_image::set_image_data( surf_image_info const &image_info, surf_create_image_info const &create_info )
{

#ifndef SQC_OBJECT_DISABLE_DRAWING
    sstl_assert( !texture );
    
    m_managed_by_graphics_server = create_info.managed_by_graphics_server;
    surf_nsize texture_raw_size;
    if (texture_memory==0) {
        if (!precalc_memory( image_info, create_info,texture_raw_size ))
            return false;
        
        premultiplied_alpha = is_format_have_alpha(image_info.format) ? create_info.premultiply_alpha : true;
    }
    
    surf_byte const *raw = image_info.get_data();
    //raw can be 0 if we want just to create image without data
//        if (!raw)
//            return false;
    
    current_tiled = tile_flag_none;

    // calculate texture size and get data
    
    const surf_byte   *data = 0;

    bool right = texture_size.cx!=texture_raw_size.cx;
    bool bottom = texture_size.cy!=texture_raw_size.cy;
#ifdef IMAGE_LOAD_ALL
    surf_byte * new_data = 0;
#endif
    if ( !right && !bottom ) {
        data = raw;
        // Создадим текстуру и загрузим данные одним вызовом glTexImage2D
    }
#ifdef IMAGE_LOAD_ALL
    else if (image_info.compressed == surf_compressed_texture_none ){
        new_data = new surf_byte[ texture_raw_size.cx * texture_raw_size.cy * bpp ];
        for ( int i = 0; i<texture_size.cy; i++ ) {
            memcpy(new_data + i * texture_raw_size.cx * bpp, raw + i * texture_size.cx * bpp, texture_size.cx * bpp);
        }
        data = new_data;
        right = bottom = false;
    }
#endif
    
    texture = render_ctx->create_texture(image_info.format);
    if (!texture)
        return false;
    
    bind();
    
    m_compression = image_info.compressed;
    
    if (image_info.compressed!=surf_compressed_texture_none) {
        texture_memory = (surf_dword)get_compressed_size(image_info.compressed,image_info.size,image_info.format);
        
        texture->create_compressed(image_info);
        
        right = bottom = 0;
    } else {
        // allocate and optionally set data (for cached textures use lock() and unlock())
    
        texture->allocate(texture_raw_size.cx, texture_raw_size.cy, data);
    }
    
    if (render_ctx->check_error(texture_name,image_info.format)) {
        texture_memory = 0;
        return false;
    }

    if (m_server && managed_by_graphics_server())
        m_server->increase_image_memory_usage(get_memory());


    texture->mark_name( texture_name.c_str() );
    
    if ( !right && !bottom ) {
        
#ifdef IMAGE_LOAD_ALL
        delete [] new_data;
#endif
        texture->complete_upload();
        return true;
    }
    else
    {

        // Код, использующий set_image_data "не готов" к тому, что справа или снизу от нужного
        // изображения в реальной текстуре будет мусор.
        // Код, использующий reset_image_data самостоятельно обеспечивает запас в поставляемых
        // raw данных, и таким образом производится экономия на дополнительных вызовах et_subimage_data
        reset_image_border();
       
        return reset_image_data_impl(raw);
    }

#endif
    return true;
}

void surf_gl_image::set_filtering( surf_gl_image_filtering f )
{
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    sstl_assert(texture);
    
    f = texture->check_filtering(f);
    
    if (filtering!=f) {
        if (m_server && managed_by_graphics_server())
            m_server->decrease_image_memory_usage(get_memory());

        bind();
        filtering = f;
        
        texture->set_filtering(filtering);
        
        if (m_server && managed_by_graphics_server())
            m_server->increase_image_memory_usage(get_memory());
    }
#endif

}

END_NAMESPACE_SURF
