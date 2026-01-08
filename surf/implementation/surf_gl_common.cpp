
#include "../surf_defs.h"
#include "surf_render_interface.h"
#include "surf_texture.h"
#include "surf/surf_image_info.h"
#include "sstl/sstl_profiler.h"
#include "sstl/sstl_dump.h"
#include "../surf_statistics_graph.h"
#include "../surf_double_buffer.h"
#include "../surf_9way_image.h"
#include "surf_ifont.h"
#include "lucida_console_regular_8.h"
#include "../surf_shader.h"

//#define DEBUG_TEX_MEMORY
//#define SURF_DEBUG_LOWRES_TEXTURES

//#define DISABLE_DEBUG_TEXT


#ifdef DEBUG_TEX_MEMORY
static surf::surf_dword   g_real_textures_mem_usage = 0;
static void print_usage() {
    if ( g_real_textures_mem_usage > 1024 * 1024 ) {
        surf_info() << "### TEXTURES : " << g_real_textures_mem_usage / (1024*1024) << "Mb";
    } else if ( g_real_textures_mem_usage > 1024  ) {
        surf_info() << "### TEXTURES : " << g_real_textures_mem_usage / (1024) << "Kb";
    } else {
        surf_info() << "### TEXTURES : " << g_real_textures_mem_usage  << "b";
    }
}
static void release_texture( surf::surf_dword size ) {
    if (g_real_textures_mem_usage>=size) {
        g_real_textures_mem_usage-=size;
    }
    if (size)
        print_usage();
}
static void allocate_texture( surf::surf_dword size ) {
    g_real_textures_mem_usage+=size;
    print_usage();
}
#endif
#include "surf_gl_image.h"

#ifdef SURF_DEBUG_IMAGES
        surf::surf_gl_image* surf::surf_gl_image::m_head_link = 0;
#endif

#include "sstl/sstl_defs.h"


#include "sstl/sstl_functional.h"
#include "../surf_3d_camera.h"
//using namespace sstl::placeholders;


NAMESPACE_SURF


#ifndef SQC_OBJECT_DISABLE_DRAWING
const surf_nsize surf_gl_image::m_empty_tex_size = surf_nsize(1,1);
#endif

surf_render_interface::workarounds::workarounds()
: flush_data(false),
  flush_data_submitted_limit(1024*4),
  pot_rt(false),
  flush_tex_data(false),
  disable_sampler_bias(false)
{}


const surf_string surf_graphics_server::workaround_pot_rt                     = "pot_rt";
const surf_string surf_graphics_server::workaround_flush_data                 = "flush_data";
const surf_string surf_graphics_server::workaround_flush_data_submitted_limit = "flush_data_submitted_limit";
const surf_string surf_graphics_server::workaround_flush_tex_data             = "flush_tex_data";
const surf_string surf_graphics_server::workaround_disable_sampler_bias       = "disable_sampler_bias";




static bool is_power_of_two(int number)
{
    return ((number - 1) & number) == 0;
}


bool surf_texture::is_npot() const {
    return !is_power_of_two(m_raw_size.cx) || !is_power_of_two(m_raw_size.cy);
}




static size_t m_texture_fill_buffer_size = 0;
static surf_byte* m_texture_fill_buffer = 0;
surf_byte*  get_texture_fill_buffer(size_t size) {
    if (size > m_texture_fill_buffer_size) {
        if ( m_texture_fill_buffer ) {
            delete [] m_texture_fill_buffer;
            m_texture_fill_buffer = 0;
        }
        m_texture_fill_buffer = new surf_byte [ size ];
        std::fill(m_texture_fill_buffer,m_texture_fill_buffer+size,0);
        m_texture_fill_buffer_size = size;
    }
    return m_texture_fill_buffer;
}

bool surf_math_used_neon();


    








//
//
//



static size_t g_surf_graphics_servers_amount = 0;
SSTL_BEGIN_BASIC_OBJECT(surf_graphics_server)
SSTL_END_OBJECT()

surf_graphics_server::surf_graphics_server( surf_image_loader &l, surf_font_loader &f, surf::surf_smile_service_ptr smile_service )
    : image_loader( l )
    , font_loader( f )
    , m_debug_graph_visible(false)
    , m_fps_visible(false)
    , m_render_target_memory(0)
    , m_managed_images_memory(0)
    , m_cursor_visible(false)
    , m_smile_service(smile_service)
    , m_use_ciu_bundle(false)
{
    if (g_surf_graphics_servers_amount) {
        surf_error() << "create more that one graphic server :" << g_surf_graphics_servers_amount << surf_endl();
    }
    ++g_surf_graphics_servers_amount;
#ifdef TEST_PERFORMANCE
    m_debug_texts_visible = true;
    m_debug_texts_offset = 0;
#endif
    
    m_empty_font.reset( new surf_font( surf_ifont_ptr() ) );
    
}
void dump_all_fonts();

#ifdef SURF_DEBUG_IMAGES
void dump_all_textures() {
    surf_gl_image::dump_all_textures();
}
#endif

surf_graphics_server::~surf_graphics_server() {
    surf_verbose() << "surf_graphics_server::~surf_graphics_server" << surf_endl();
    
    if (!g_surf_graphics_servers_amount) {
        surf_error() << "multiple call delete graphic server" << surf_endl();
    }
    --g_surf_graphics_servers_amount;
    
    //dump_images_cache();
    
    reset_caches();
    
    m_getpixel_target.reset();
    m_empty_image.reset();

    m_double_buffers.clear();
    m_frames_graph_ptr.reset();
    m_frame_time_graph_ptr.reset();
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    reset_caches();

#ifdef SURF_DEBUG_IMAGES
    dump_all_textures();
#endif
    dump_all_fonts();
#endif

#ifndef SQC_BUILD_WITHOUT_RESOURCES_MANAGER
    sstl_assert(m_managed_images_memory==0 && "not all textures released on terminate");
    sstl_assert(m_render_target_memory==0 && "not all render targets released on terminate");
#endif
    
#ifdef TEST_PERFORMANCE
    m_debug_texts.clear();
#endif
}
//


void initialize_neon();

void surf_graphics_server::init() {

    image_loader.set_render_api( get_api() );
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_frames = 0;
    m_average_frames = 0;
    m_fps = 0.0f;
    m_average_fps = 0.0f;
    m_draw_calls = 0.0f;
    m_last_time = m_average_last_time =  sstl::sstl_time_game.get_current_time_mks();

    surf_info() << "use NEON: " << surf_math_used_neon();

    initialize_neon();

    init_system();
    
#endif
    m_image_cache["empty"] = get_empty_image();

    init_frames_graph();
}

void surf_graphics_server::begin_frame(surf_context_ptr ctx, bool drawing) {
    if (drawing && m_renderer.empty()) {
        init();
    }
    sstl_assert(g_surf_graphics_servers_amount);
#ifndef SQC_OBJECT_DISABLE_DRAWING
    get_render_interface()->begin_frame(ctx->get_screen_size(), drawing);
#endif
    ctx->set_color(surf_color(1,1,1,1));
    ctx->set_transform(surf_transform());
    ctx->reset_clip();

#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (drawing) {
        m_frames++;
        m_average_frames++;

        sstl::time_mks now = sstl::sstl_time_game.get_current_time_mks();
        sstl::time_mks delta = now - m_last_time;
        if (delta > 1000000 / 5.0) {
            m_fps = float(m_frames*1000000)/delta;
            m_draw_calls = float(get_render_interface()->pop_flush_counter())/m_frames;
            m_frames = 0;
            m_last_time = now;

            if (m_frames_graph_ptr)
                m_frames_graph_ptr->add_value(m_fps);
        }

        delta = now - m_average_last_time;
        if (delta > 5000000) {
            m_average_fps = (double(m_average_frames)/delta)*1000000.0;
            m_average_frames = 0;
            m_average_last_time = now;
        }

        if (m_frame_time_graph_ptr) {
            static sstl::time_mks last_time = 0;
            if (last_time==0) {
                last_time = now;
            } else {
                m_frame_time_graph_ptr->add_value(0.001f*(now-last_time));
                last_time = now;
            }
        }
    }
    
    if (on_begin_frame_callback)
        on_begin_frame_callback();
#endif
}

void surf_graphics_server::init_frames_graph() {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (!m_debug_graph_visible)
        return;
    surf_byte image_data[4] = {static_cast<surf_byte>(0.2 * 255), static_cast<surf_byte>(0.2 * 255), static_cast<surf_byte>(0.2 * 255), 160};
    surf_image_info info;
    info.assign_data(image_data,4);
    info.size = surf_nsize(1,1);
    info.format = surf_pixel_format_rgba8;
    surf_create_image_info ci;
    
    m_frames_graph_ptr = sstl::shared_ptr<surf_statistics_graph>(new surf_statistics_graph());
    m_frames_graph_ptr->init(100,50,*this);
    m_frames_graph_ptr->set_max_value(60.0);
    m_frames_graph_ptr->set_red_value(15.0);
    
    m_frame_time_graph_ptr = sstl::shared_ptr<surf_statistics_graph>(new surf_statistics_graph());
    m_frame_time_graph_ptr->init(200,50, *this);
    m_frame_time_graph_ptr->set_max_value(1000.0f/10.0f);
    m_frame_time_graph_ptr->set_red_value(1000.0f/30.0f);
#endif
}

static surf_string  m_game_info;

void surf_graphics_server::end_frame(surf_context_ptr ctx, bool drawing) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    
    sstl_assert(g_surf_graphics_servers_amount);
    if (drawing) {
        m_images_frame_cache.clear();
    
#ifdef TEST_PERFORMANCE
        set_debug_text("graphics_server",
                   "render_targets: " + sstl::print_memory_size(m_render_target_memory) + " images: " + sstl::print_memory_size(m_managed_images_memory));
#endif


    
        if (m_frames_graph_ptr) {
            ctx->set_transform( surf_transform().translate(surf_point(2,ctx->get_screen_size().cy - 52.0)) );
            m_frames_graph_ptr->draw(ctx);
        }
        if (m_frame_time_graph_ptr) {
            ctx->set_transform( surf_transform().translate(surf_point(ctx->get_screen_size().cx/2,ctx->get_screen_size().cy - 52.0)) );
            m_frame_time_graph_ptr->draw(ctx);
        }

        get_render_interface()->flush();
        float hdpi_scale = 2.0;
        ctx->set_transform( surf_transform().scale(hdpi_scale) );

        int y = 7;
        int x = 5;

#ifdef TEST_PERFORMANCE

        y-=m_debug_texts_offset;

//        surf::surf_string real_used = surf_gl_impl::get_real_memory_usage();
//        if (!real_used.empty())
//        {
//            ctx->debug_draw_text(surf::surf_point(x,y), real_used.c_str());
//            y+=12;
//        }
        if (m_debug_texts_visible) {
            for ( std::map<surf_string,surf_string>::const_iterator i= m_debug_texts.begin();i!=m_debug_texts.end();++i) {
                const surf_string& entry = i->first + ": " + i->second;
                ctx->debug_draw_text(surf::surf_point(x,y), entry.c_str());
                y+=12;
            }
        }

        if (m_debug_texts_visible) {
            if (m_debug_texts_offset>0)
                m_debug_texts_offset-=12;
            else if (m_debug_texts_offset<0) {
                m_debug_texts_offset++;
            }
        } else {
            if (y>5) {
                m_debug_texts_offset+= 12;
            }else if(y<5) {
                m_debug_texts_offset--;
            }
        }
        if (m_debug_texts_visible)
#endif

#ifndef TEST_PERFORMANCE
        if (m_fps_visible)
#endif
        {
            if (!m_game_info.empty()) {
                ctx->debug_draw_text(surf::surf_point(x,y), m_game_info.c_str());
                y += 12;
            }
            const int buff_size = 64;
            char buf[buff_size];
            if (get_api() == surf::surf_render_api_metal) {
                ::snprintf(buf, buff_size, "fps(MTL): %0.2f(%0.2f) draw_calls: %0.2f", m_fps, m_average_fps, m_draw_calls);
            } else if (get_api() == surf::surf_render_api_directx) {
                ::snprintf(buf, buff_size, "fps(DX): %0.2f(%0.2f) draw_calls: %0.2f", m_fps, m_average_fps, m_draw_calls);
            } else {
                ::snprintf(buf, buff_size, "fps(ES2): %0.2f(%0.2f) draw_calls: %0.2f", m_fps, m_average_fps, m_draw_calls);
            }

            if (m_fps_visible)
            {
                ctx->set_transform(surf::surf_transform().translate(x,y).scale(2));
                ctx->debug_draw_text(surf::surf_point(0,0), buf);
                y += 12;
            } else {
                ctx->debug_draw_text(surf::surf_point(x,y), buf);
                y += 12;
            }
            
        }

        process_fonts_cache();
    } /// drawing
    
    get_render_interface()->end_frame(drawing);
    
#endif /*SQC_OBJECT_DISABLE_DRAWING*/
}


#ifdef TEST_PERFORMANCE
std::map<surf_string,surf_string>   surf_graphics_server::m_debug_texts;

void    surf_graphics_server::set_debug_text( const surf_string& key, const surf_string& value) {
    m_debug_texts[key]=value;
}

void surf_graphics_server::set_debug_text_visible( bool v ) {
    m_debug_texts_visible = v;
}
#endif

void surf_graphics_server::set_debug_graph_visible(bool v) {
    m_debug_graph_visible = v;
    if (!m_debug_graph_visible) {
        m_frames_graph_ptr.reset();
        m_frame_time_graph_ptr.reset();
    }else{
        if (!m_frames_graph_ptr)
            init_frames_graph();
    }
}

void surf_graphics_server::set_debug_fps_visible(bool v) {
    m_fps_visible = v;
}

void surf_graphics_server::set_debug_game_info( const surf_string& info ) {
    m_game_info = info;
}

bool surf_graphics_server::load_shader_source(surf_shader& shader, const surf_string& name)
{
    sstl::sstl_buffer source;
    if(!image_loader.load_source(name, source))
    {
        return false;
    }
    return shader.set_source(source);
}

surf_image_ptr surf_graphics_server::create_image(const surf_string& name)
{
	if (name.empty())
		return nullptr;
    
	if (auto it = m_image_cache.find(name); it != m_image_cache.end())
	{
		if (auto img = it->second.lock())
		{
			m_images_frame_cache[name] = img;
			return img;
		}
    }    
    
    surf_create_image_info info;
    info.reduce_bitwidth = false;

    auto img = create_image_ex( name, info ); 
    if (img) {
        m_image_cache[ name ]  = img;
        m_images_frame_cache[name] = img;

		return img;
    }

    return nullptr;
}

void  surf_graphics_server::dump_images_cache() const {
    surf_info() << "----- images cache entries : ------" << surf_endl();
    for (image_cache_map::const_iterator it = m_image_cache.begin();it!=m_image_cache.end();++it) {
        surf_info() << it->first << surf_endl();
    }
    surf_info() << "----- ---------------------- ------" << surf_endl();
}

void surf_graphics_server::increase_image_memory_usage(const surf::surf_ddword& size){
    m_managed_images_memory += size;
}

void surf_graphics_server::decrease_image_memory_usage(const surf::surf_ddword& size){
    sstl_assert(m_managed_images_memory >= size);
    m_managed_images_memory -= size;
}

void surf_graphics_server::increase_rendertarget_memory_usage(const surf::surf_ddword& size){
    m_render_target_memory += size;
}

void surf_graphics_server::decrease_rendertarget_memory_usage(const surf::surf_ddword& size){
    sstl_assert(m_render_target_memory >= size);
    m_render_target_memory -= size;
}

surf_image_info_ptr surf_graphics_server::create_image_ex_raw( const surf_string& resource_id, surf_create_image_info const &info )
{
    surf_image_info_ptr result;
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (info.cache) {
        image_info_cache_map::iterator it = m_image_info_cache.find(resource_id);
        if (it!=m_image_info_cache.end()) {
            result = it->second.lock();
            if (result) return result;
        }
    }
    result.reset( new surf_image_info );
    if( !image_loader.load_image( resource_id.c_str(), *result.get(), info ) )
    {
        result.reset();
    } else if (info.cache) {
        m_image_info_cache[resource_id] = result;
    }
    
#endif /*SQC_OBJECT_DISABLE_DRAWING*/
    return result;
    
}

surf_image_ptr   surf_graphics_server::create_image_ex( const surf_string& resource_id,  surf_image_info& info, surf_create_image_info const &cinfo )
{
    surf_image_ptr img;

#ifndef SQC_OBJECT_DISABLE_DRAWING

    if (cinfo.cache) {
        img = get_cached_image(resource_id);
        if (img) return img;
    }

	if (!image_loader.post_load_image(info)) {
		return surf_image_ptr();
	}
    
    surf_gl_image_ptr impl( new surf_gl_image( resource_id, this ) );

    if (!impl->set_image_data( info, cinfo )) {
        return surf_image_ptr();
    }
    
    img = surf_image_ptr( new surf_image( this,impl ) );

    if (cinfo.cache) {
        m_image_cache[ resource_id ]  = img;
        m_images_frame_cache[resource_id] = img;
    }
#endif
    return img;
}

surf_image_ptr   surf_graphics_server::get_cached_image( const surf_string& resource_id ) {
    surf_image_ptr img;
    image_cache_map::iterator it = m_image_cache.find(resource_id);
    if (it!=m_image_cache.end()) {
        img = it->second.lock();
        m_images_frame_cache[resource_id] = img;
    }
    return img;
}

surf_string surf_graphics_server::create_temporary_video_file( const surf_string& resource_id, surf_val& scale )
{
    if ( resource_id.empty() )
    {
        return surf_string();
    }

    surf_string fn = resource_id;
    
    if (fn.find("@2x") == sstl::string::npos)
            fn += "@2x";

    const surf_string& file_name1 = image_loader.copy_video(fn);
    if(!file_name1.empty())
    {
        scale = 0.5f;
        return file_name1;
    }
    
    const surf_string& file_name2 = image_loader.copy_video(resource_id);
    if(!file_name2.empty())
    {
        scale = 1.0;
        return file_name2;
    }
    
    return surf_string();
}
bool surf_graphics_server::remove_file( const surf_string& path )
{
    return image_loader.remove_file(path);
}

surf_image_ptr surf_graphics_server::create_image_ex( const surf_string& resource_id, surf_create_image_info const &cinfo ) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    //surf_string  name = resource_id;
    if ( resource_id.empty() )
        return surf_image_ptr();
  
    if (cinfo.cache) {
        surf_image_ptr img = get_cached_image(resource_id);
        if (img) return img;
    }
    
    surf_image_info info;
    if (!image_loader.load_image( resource_id.c_str(), info, cinfo )) {
    	return surf_image_ptr();
    }
    
    surf_image_ptr img = create_image_ex(resource_id,info,cinfo);
    
    return img;
#else
    return surf_image_ptr();
#endif
}


surf_curve_ptr surf_graphics_server::create_curve() {
    surf_curve_ptr  curve( new surf_curve() );
    return curve;
}



surf_rendertarget_ptr surf_graphics_server::get_getpixel_target() {
	if (!m_getpixel_target) {
#ifdef SQC_3D
        surf_nsize size = surf_nsize(32,32);
#else
		surf_nsize size = surf_nsize(16,16);
#endif
        m_getpixel_target = create_target(size.cx, size.cy, surf_pixel_format_rgba8, surf_rendertarget_mode_target);
	}
	return m_getpixel_target;
}

surf_image_ptr   surf_graphics_server::get_empty_image() {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (!m_empty_image) {
        m_empty_image = surf_image_ptr( new surf_image( this, surf_gl_image_ptr(new surf_gl_image("empty", this))));
    }
#endif
    return m_empty_image;
}

void surf_graphics_server::cache_generated_image( const surf_string& name, const surf_image_ptr& image ) {
    surf_verbose() << "surf_graphics_server::cache_generated_image" << name;
    m_generated_image_cache[name] = image;
}

surf_image_ptr surf_graphics_server::get_cached_generated_image( const surf_string& name ) {
    surf_image_ptr img;
    image_cache_map::iterator it = m_generated_image_cache.find(name);
    if (it!=m_generated_image_cache.end()) {
        img = it->second.lock();
    }
    return img;
}


void    surf_graphics_server::reset_caches() {
    m_hard_font_cahce.clear();
    m_images_frame_cache.clear();
    m_image_cache.clear();
    m_generated_image_cache.clear();
    m_font_content_map.clear();
    m_soft_fonts_cache.clear();
}




surf_ddword surf_graphics_server::render_target_memory() const {
    return m_render_target_memory;
}

surf_ddword surf_graphics_server::textures_memory() const {
    return m_managed_images_memory;
}

void surf_graphics_server::dump_resources()
{
#ifdef SURF_DEBUG_IMAGES
    surf_gl_image::dump_all_textures();
#endif
}


bool surf_graphics_server::is_cursor_visible() const {
    return m_cursor_visible;
}

void surf_graphics_server::set_cursor_visible(bool val) {
    m_cursor_visible = val;
}


surf_shader_program_ptr surf_graphics_server::get_cached_shader( const surf_string& name ) const {
    std::map<surf_string,surf_shader_program_ptr>::const_iterator it = m_shaders_cache.find(name);
    if (it!=m_shaders_cache.end()) return it->second;
    return surf_shader_program_ptr();
}

void surf_graphics_server::set_cahced_shader( const surf_string& name, const surf_shader_program_ptr& shdr) {
	if (shdr)
	{
		m_shaders_cache[name] = shdr;
	}
	else
	{
		m_shaders_cache.erase(name);
	}
}

surf_double_buffer_ptr  surf_graphics_server::get_double_buffer( const surf_string& name ) const {
    std::map<surf_string, surf_double_buffer_ptr>::const_iterator it = m_double_buffers.find(name);
    if (it != m_double_buffers.end()) return it->second;
    return surf_double_buffer_ptr();
}

void surf_graphics_server::set_double_buffer( const surf_string& name, const surf_double_buffer_ptr& buffer) {
    m_double_buffers[name] = buffer;
}

#ifdef TEST_PERFORMANCE
struct test_data {
    surf::surf_image_ptr test_image;
    surf::surf_image_ptr test_tile;
    surf::surf_font_ptr test_font;
    surf::surf_rendertarget_ptr test_rt;
    
    struct pattern_button {
        surf::surf_image_ptr brush;
        surf::surf_9way_image_ptr mask;
        surf::surf_9way_image_ptr glass;
    };
    pattern_button	btn_gift_normal;
    void draw_pattern_button(  surf::surf_context_ptr ctx,pattern_button& btn, const surf::surf_rect& r ) {
        surf::surf_image_ptr old_brush = ctx->get_brush();
        ctx->set_brush( btn.brush );
        if ( btn.mask )
            btn.mask->draw( ctx, r );
        ctx->set_brush( old_brush );
        btn.glass->draw( ctx, r );
    }
    surf::surf_9way_image_ptr create_9way_image( surf::surf_graphics_server& gs,const char* file,
                                                const surf::surf_rect& offset,
                                                bool draw_center = true,
                                                surf::surf_draw_image_flags flags  = 0) {
        surf::surf_9way_info  info( offset.x, offset.y, offset.cx, offset.cy );
        info.tile_flag = flags;
        info.draw_center = draw_center;
        
        surf::surf_9way_image_ptr image = surf::surf_9way_image_ptr( new surf::surf_9way_image() );
        image->create( file, info, gs );
        return image;
    }
    void load(surf_graphics_server& g) {
        test_image = g.create_image("android_sq_norm");
        btn_gift_normal.brush = g.create_image("pattern_gift_normal");
        btn_gift_normal.mask = create_9way_image(g,"mask_gift_normal",surf::surf_rect(5,4,5,7));
        btn_gift_normal.glass = create_9way_image(g,"button_giftshop_normal",surf::surf_rect(5,4,5,7));
        test_tile = g.create_image("bg");
        test_font = g.create_font(32,"Arial-MT.otf");
        test_rt = g.create_target(128,128,surf::surf_pixel_format_rgba8,surf::surf_rendertarget_mode_image_gui);
    }
    void draw(surf_context& ctx,surf_graphics_server& g) {
        ctx.clear(surf::surf_color(0,0,1,1),true,0.0f);
        if (test_image) {
            //test_image->draw(&ctx,surf::surf_point(1,1));
            test_image->draw(&ctx,surf::surf_rect(10,10,30,30));
            test_image->draw(&ctx,surf::surf_rect(60,10,30,30));
            //test_image->draw(&ctx,surf::surf_point(-100,-100));
        }
        if (test_tile) {
            test_tile->draw(&ctx,surf::surf_rect(10,110,200,200),
                            surf::surf_rect(0,0,test_tile->get_size().cx,test_tile->get_size().cy),surf::tile_flag_both);
        }
        surf::surf_color clr = ctx.get_color();
        ctx.set_color(clr * surf::surf_color(1,0,0,1));
        
        g.get_empty_image()->draw(&ctx,surf::surf_rect(10,70,30,30));
        ctx.set_color(clr * surf::surf_color(0,1,0,1));
        g.get_empty_image()->draw(&ctx,surf::surf_rect(60,70,30,30));
        ctx.set_color(clr * surf::surf_color(0,0,1,1));
        g.get_empty_image()->draw(&ctx,surf::surf_rect(110,70,30,30));
        ctx.set_color(clr);
        if (!test_font) {
            
            sstl_assert(test_font);
        }
        test_font->draw(&ctx,"Test",surf::surf_point(200,10),surf::surf_size(100,50),surf::draw_string_draw_shadow_enabled,surf::surf_color(1,0,0,1),
                        surf::surf_color(0,0,0,0.5),surf::surf_size(5,-5));
        draw_pattern_button(&ctx,btn_gift_normal,surf::surf_rect(300,10,200,50));
        if (!test_rt) {
        }
        
        if (test_rt) {
            surf::surf_transform tr = ctx.get_transform();
            test_rt->bind(&ctx);
            ctx.set_transform(surf::surf_transform());
            ctx.clear(surf::surf_color(1,0,1,0.5));
            draw_pattern_button(&ctx,btn_gift_normal,surf::surf_rect(10,10,60,60));
            test_rt->unbind(&ctx);
            ctx.set_transform(tr);
            test_rt->get_image()->draw(&ctx,surf::surf_point(300,100));
            test_rt->get_image()->draw(&ctx,surf::surf_rect(450,100,50,50),surf::surf_rect(0,128-50,50,50));
        }
        {
            surf::surf_color crnt = ctx.get_color();
            surf::surf_nsize sz = test_image->get_size();
            for (int y=0;y<sz.cy;y+=2) {
                //int x = 5*2;
                //int y = 6*2;
                for (int x=0;x<sz.cx;x+=2) {
                    surf::surf_color clr = test_image->get_color(surf::surf_npoint(x,y));
                    //clr.a = 1.0f;
                    //clr.r = 1.0f;
                    ctx.set_color(crnt*clr);
                    g.get_empty_image()->draw(&ctx, surf::surf_rect(420+x*5,300+y*5,8,8));
                    ctx.set_color(crnt);
                }
            }
            ctx.set_color(crnt);
        }
    }
};
void surf_graphics_server::test_render(surf_context_ptr ctx) {
    static test_data *td = 0;
    if (!td) {
        td = new test_data();
        td->load(*this);
    }
    td->draw(*ctx, *this);
}
#endif

void surf_graphics_server::set_zoom_data(const zoom_data& zoom){
    m_zoom_data=zoom;
}

const zoom_data& surf_graphics_server::get_zoom_data() const{
    return m_zoom_data;
}

void surf_graphics_server::set_workaround(const surf_string &name, bool enabled)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    surf_render_interface* render_face = get_render_interface();
    if (name == workaround_pot_rt) {
        render_face->workarounds_set.pot_rt = enabled;
    } else if (name == workaround_flush_data) {
        render_face->workarounds_set.flush_data = enabled;
    } else if (name == workaround_flush_tex_data) {
        render_face->workarounds_set.flush_tex_data = enabled;
    } else if (name == workaround_disable_sampler_bias){
        render_face->workarounds_set.disable_sampler_bias = enabled;
    } else {
        surf_info() << "unknown workaround: " << name;
        return;
    }
    surf_info() << "set workaround: " << name << " to " << enabled;
#endif
}

void surf_graphics_server::set_workaround_param(const surf_string &name, int val)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    surf_render_interface* render_face = get_render_interface();
    if (name == workaround_flush_data_submitted_limit) {
        render_face->workarounds_set.flush_data_submitted_limit = val;
    } else {
        surf_info() << "unknown workaround: " << name;
        return;
    }
    surf_info() << "set workaround: " << name << " to " << val;
#endif
}


bool surf_graphics_server::get_workaround(const surf_string &name) const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    const surf_render_interface* render_face = get_render_interface();
    if (name == workaround_disable_sampler_bias)
        return render_face->workarounds_set.disable_sampler_bias;
    
    if (name == workaround_pot_rt)
        return render_face->workarounds_set.pot_rt;
    
    if (name == workaround_flush_data)
        return render_face->workarounds_set.flush_data;
    
    if (name == workaround_flush_tex_data)
        return render_face->workarounds_set.flush_tex_data;
    
    surf_info() << "unknown workaround: " << name << ". Returning FALSE";
    return false;
#else
    return false;
#endif
}


bool    surf_graphics_server::get_last_graphics_error(surf_string& error_msg) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return get_render_interface()->get_last_graphics_error(error_msg);
#else
    return false;
#endif
}

bool    surf_graphics_server::get_first_graphics_error(surf_string& error_msg) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return get_render_interface()->get_first_graphics_error(error_msg);
#else
    return false;
#endif
}


END_NAMESPACE_SURF

// ----------------------------------------------------------------------------------------------
// enum definitions

SSTL_BEGIN_ENUM(surf::surf_font_outline_type)
SSTL_ENUM_ITEM("none",      surf::surf_font_outline_type_none)
SSTL_ENUM_ITEM("internal",  surf::surf_font_outline_type_internal)
SSTL_ENUM_ITEM("single",    surf::surf_font_outline_type_external_single)
SSTL_ENUM_ITEM("double",    surf::surf_font_outline_type_external_double)
SSTL_ENUM_ITEM("triple",    surf::surf_font_outline_type_external_triple)
SSTL_END_ENUM

SSTL_BEGIN_ENUM(surf::surf_render_api)
SSTL_ENUM_ITEM("opengl",    surf::surf_render_api_opengl)
SSTL_ENUM_ITEM("metal",     surf::surf_render_api_metal)
SSTL_ENUM_ITEM("direcx",    surf::surf_render_api_directx)
SSTL_END_ENUM

// ----------------------------------------------------------------------------------------------




