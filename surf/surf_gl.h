#ifndef SURF_GL_H
#define SURF_GL_H

#include "surf_defs.h"
#include "surf_transform2d.h"
#include "surf_smile_service.h"
#include "sstl/sstl_time.h"
#include "sstl/sstl_type_info.h"


NAMESPACE_SURF

class surf_graphics_server;
class surf_context;
struct surf_render_interface;
END_NAMESPACE_SURF

#include "surf_context_state.h"
#include "iface_pen_result_requester.h"

NAMESPACE_SURF
class surf_texture;
typedef sstl::intrusive_ptr<surf_texture> surf_texture_ptr;
END_NAMESPACE_SURF


#include "surf_context.h"
#include "surf_font_content.h"
#include "surf_curve.h"

NAMESPACE_SURF





class surf_gl_image;
typedef sstl::intrusive_ptr<surf_gl_image> surf_gl_image_ptr;





class surf_graphics_server;



struct surf_create_image_info;
struct surf_image_info;

END_NAMESPACE_SURF

#include "surf_image.h"

NAMESPACE_SURF

//---font---
enum surf_font_outline_type
{
    surf_font_outline_type_none,
    surf_font_outline_type_internal,
    surf_font_outline_type_external_single,
    surf_font_outline_type_external_double,
    surf_font_outline_type_external_triple,
};

struct surf_bitmap_font_content : public surf_font_content {

    typedef std::vector<std::pair<unsigned int, surf_rect> > rect_vector_t;
    rect_vector_t mapping;
    surf_image_ptr image;
};

class surf_ifont;
typedef sstl::intrusive_ptr<surf_ifont> surf_ifont_ptr;

END_NAMESPACE_SURF

#include "surf_font.h"

#include "surf_image_loader.h"
#include "surf_font_loader.h"
#include "surf_rendertarget.h"

NAMESPACE_SURF

static inline std::ostream& operator << ( std::ostream& os, const surf_pixel_format pf ) {
    switch (pf) {
        case surf_pixel_format_rgba8:   return os << "rgba8";
        case surf_pixel_format_rgba8_direct: return os << "rgba8_direct";
        case surf_pixel_format_rgbx8:   return os << "rgbx8";
        case surf_pixel_format_rgb8:    return os << "rgb8";
        case surf_pixel_format_rgba4:   return os << "rgba4";
        case surf_pixel_format_rgb565:  return os << "rgb565";
        case surf_pixel_format_a8:      return os << "a8";
        case surf_pixel_format_unknown:      return os << "unknown";
    }
    sstl_assert(false && "unknown pixel format");
    return os << "unknown";
}

enum surf_rendertarget_mode {
    surf_rendertarget_mode_target,      /// just target
    surf_rendertarget_mode_image,       /// just image
    surf_rendertarget_mode_image_gui,   /// rendertarget with image for gui-usage ( may be hdpi-scaled )

    surf_rendertarget_enable_depth_buffer = 8,
    surf_rendertarget_enable_stencil_buffer = 1 << 4
};

class surf_statistics_graph;
//class surf_gl_image;
//struct surf_rendertarget::implementation;

class surf_shader;

class surf_graphics_server {
    SSTL_DECLARE_BASIC_OBJECT(surf_graphics_server)
public:
    surf_graphics_server( surf_image_loader &l, surf_font_loader &f, surf::surf_smile_service_ptr smile_service );
    virtual ~surf_graphics_server();
protected:
    virtual void init_system() = 0;
    void init();
    void init_frames_graph();
public:

    virtual surf_render_api get_api() const = 0;

    bool    get_last_graphics_error(surf_string& error_msg);
    bool    get_first_graphics_error(surf_string& error_msg);

#ifdef TEST_PERFORMANCE
public:
    void set_test_perf(const bool test_perf)
    {
        set_debug_text_visible(test_perf);
    }
#endif
    static const surf_string workaround_pot_rt;
    static const surf_string workaround_flush_data;
    static const surf_string workaround_flush_data_submitted_limit;
    static const surf_string workaround_flush_tex_data;
    static const surf_string workaround_disable_sampler_bias;

    surf_image_ptr   create_image( const surf_string& resource_id ) ;
    surf_image_ptr   create_image_ex( const surf_string& resource_id, surf_image_info& info, surf_create_image_info const &cinfo ) ;
    surf_image_ptr   create_image_ex( const surf_string& resource_id, surf_create_image_info const &info ) ;
    surf_image_ptr   get_cached_image( const surf_string& resource_id ) ;
    
    surf_string      create_temporary_video_file( const surf_string& resource_id, surf_val& scale );
    bool             remove_file( const surf_string& path );
    
    surf_image_info_ptr create_image_ex_raw( const surf_string& resource_id, surf_create_image_info const &info ) ;
    surf_font_ptr    create_font(const surf_val& face_size , const surf_string& face_name, const surf_val& face_spacing = 0.f) ;
    surf_font_ptr    create_font_outline(surf_font_ptr initial_font,
                                         surf_font_outline_type outline_type,
                                         bool outline_soft) ;
    surf_font_ptr   create_font_inner_shadow(surf_font_ptr font, surf_point offset) ;

    surf_curve_ptr   create_curve() ;
	surf_rendertarget_ptr get_getpixel_target() ;
	virtual surf_rendertarget_ptr create_target( surf_dword w, surf_dword h, surf_pixel_format format, surf_rendertarget_mode mode )  = 0;

	surf_image_ptr  get_empty_image() ;

    float get_fps() const {return m_fps;}
    double get_average_fps() const { return ((int)(m_average_fps * 100)) / 100.; /*two digits after dot*/ }

    const surf_string& get_renderer() const  { return m_renderer; }

    void    reset_caches();

    virtual void    finish() = 0;

    enum font_type {
        ft_truetype,
        ft_bitmap
    };

    void set_font_mapping( const surf_string& from, const surf_string& to, font_type type = ft_truetype);
    void reset_font_mapping( const surf_string& from );

    virtual surf_ibuffer_ptr    create_ibuffer( const void* data, size_t size , surf_primitives_type prim_type)  = 0;
    virtual surf_vbuffer_ptr    create_vbuffer( const void* data, size_t size )  = 0;
    virtual surf_uniforms_buffer_ptr create_uniforms_buffer( size_t size )  = 0;

    virtual surf_fshader_ptr    create_fshader( const surf_string& name) = 0;
    virtual surf_vshader_ptr    create_vshader( const surf_string& name) = 0;
    
    bool load_shader_source(surf_shader& shader, const surf_string& name);
    
    virtual surf_shader_program_ptr create_shader_program( const surf_string& name ) = 0;

    virtual surf_mesh_ptr create_mesh( const surf_string& name ) = 0;

#ifdef TEST_PERFORMANCE
    static void    set_debug_text( const surf_string& key, const surf_string& value);
    void set_debug_text_visible( bool v );
    void test_render(surf_context_ptr ctx);
#endif
    void set_debug_graph_visible( bool v );
    void set_debug_fps_visible( bool v );
    static void set_debug_game_info( const surf_string& info );

    surf_shader_program_ptr get_cached_shader( const surf_string& name ) const ;
    void set_cahced_shader( const surf_string& name, const surf_shader_program_ptr& shdr) ;
    surf_double_buffer_ptr  get_double_buffer( const surf_string& name ) const ;
    void set_double_buffer( const surf_string& name, const surf_double_buffer_ptr& buffer) ;

    virtual bool is_compressed_format_supported( surf_compressed_texture_format fmt ) const  = 0;
    surf_ddword render_target_memory() const ;
    surf_ddword textures_memory() const ;

    void dump_resources();

    void set_workaround(const surf_string& name, bool enabled);
    void set_workaround_param(const surf_string& name, int val);
    bool get_workaround(const surf_string& name) const;

    void set_zoom_data(const zoom_data& zoom);
    const zoom_data& get_zoom_data() const;

    bool is_cursor_visible() const;
    void set_cursor_visible(bool val);

    virtual bool is_feature_supported( surf_render_feature feature ) const  = 0;

    void cache_generated_image( const surf_string& name, const surf_image_ptr& image );
    surf_image_ptr get_cached_generated_image( const surf_string& params );
    
    void on_begin_frame_subscribe( sstl::function<void()> cb ) { on_begin_frame_callback = cb; }
    void on_begin_frame_reset() { on_begin_frame_callback = sstl::function<void()>(); }
    
    void reload_font(const surf_string& face_name);
protected:
    sstl::function<void()> on_begin_frame_callback;
    void begin_frame(surf_context_ptr ctx, bool drawing);
    void end_frame(surf_context_ptr ctx, bool drawing);
    friend class surf_context;
    sstl::string create_font_key( const surf_string& face_name, const surf_val& face_size, const surf_val& face_spacing, surf_word stroke_size ) const ;
    surf_font_content_ptr get_font_content( const surf_string& face_name, font_type type );
    void  dump_images_cache() const;
    void increase_image_memory_usage(const surf::surf_ddword& size);
    void decrease_image_memory_usage(const surf::surf_ddword& size);
    void increase_rendertarget_memory_usage(const surf::surf_ddword& size);
    void decrease_rendertarget_memory_usage(const surf::surf_ddword& size);
protected:
    surf_image_loader	&image_loader;
	surf_font_loader	&font_loader;
private:
    typedef std::map<sstl::string,surf_font_content_ptr > font_content_map;
    font_content_map    m_font_content_map;
	surf_rendertarget_ptr	m_getpixel_target;
    typedef std::map<sstl::string,sstl::weak_ptr<surf_font> > font_soft_cache_map;
    font_soft_cache_map m_soft_fonts_cache;
    typedef std::map<sstl::string,sstl::weak_ptr<surf_image> > image_cache_map;
    image_cache_map m_image_cache;
    std::map<sstl::string,surf_image_ptr >   m_images_frame_cache;
    typedef std::map<sstl::string,sstl::weak_ptr<surf_image_info> > image_info_cache_map;
    image_info_cache_map    m_image_info_cache;
    surf_image_ptr  m_empty_image;
    struct font_hard_cache_entry{
        surf_font_ptr   hold;
        sstl::time_mks  time;
    };
    typedef std::list<font_hard_cache_entry> font_hard_cache;
    font_hard_cache m_hard_font_cahce;
    size_t  m_frames;
    float   m_fps;
    sstl::time_mks  m_last_time;
    size_t  m_average_frames;
    float  m_average_fps;
    float  m_draw_calls;
    sstl::time_mks  m_average_last_time;
    void    process_fonts_cache();
    surf_font_ptr get_cached_font(const surf_string& key);

    struct mapping_info {
        mapping_info() : type(ft_truetype){}
        mapping_info(const surf_string& _mapping,
                     font_type _type) : mapping(_mapping), type(_type){}

        surf_string mapping;
        font_type   type;
    };
    typedef std::map<surf_string, mapping_info> mapping_map_t;
    mapping_map_t m_fonts_mapping;
#ifdef TEST_PERFORMANCE
    static std::map<surf_string,surf_string>   m_debug_texts;
    bool    m_debug_texts_visible;
    int     m_debug_texts_offset;
#endif
    bool    m_debug_graph_visible;
    sstl::shared_ptr<surf_statistics_graph> m_frames_graph_ptr;
    sstl::shared_ptr<surf_statistics_graph> m_frame_time_graph_ptr;
    bool    m_fps_visible;
    bool    m_use_ciu_bundle;
    bool    m_cursor_visible;
    zoom_data m_zoom_data;

    std::map<surf_string, surf_shader_program_ptr>   m_shaders_cache;
    std::map<surf_string, surf_double_buffer_ptr>    m_double_buffers;

    surf::surf_ddword m_render_target_memory;
    surf::surf_ddword m_managed_images_memory;


    friend class surf_gl_image;
    friend struct surf_rendertarget_impl;

    class surf_context;
    virtual surf_render_interface* get_render_interface() = 0;
    virtual const surf_render_interface* get_render_interface() const = 0;

    surf_font_ptr m_empty_font;
    
    image_cache_map m_generated_image_cache;
protected:
    surf_string m_renderer;
    surf::surf_smile_service_ptr m_smile_service;
};

typedef sstl::shared_ptr<surf_graphics_server>  surf_graphics_server_ptr;

END_NAMESPACE_SURF

SSTL_DECLARE_ENUM(surf::surf_font_outline_type)
SSTL_DECLARE_ENUM(surf::surf_render_api)

#endif //SURF_GL_H
