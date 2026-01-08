#define generic GenericFromFreeTypeLibrary

#include "surf_gl_font.h"
#include "sqc/sqc_file_api.h"
#ifndef SQC_OBJECT_DISABLE_DRAWING
#include "FTGL/ftgles.h"
#include "FTGL/FTGLTextureFont.h"
#include "FTGL/FTSimpleLayout.h"
#endif

#include "../../utils/crc32utils.h"
#include "sstl/sstl_utf8.h"
#include "sstl/sstl_hash.h"
#include "sstl/sstl_memory.h"
#include "surf_ifont.h"
#include "surf_bitmap_font.h"

#include <limits>

#include "surf_render_interface.h"

#include "../../milk/milk_edit.h"

NAMESPACE_SURF

//#define SURF_DEBUG_FONTS

//static const surf_font_content emty_font_content;

static const int surf_font_hard_cache_ttl = 1000*10;    /// 10 s

static const surf_string truncation_string(" … ");

#ifdef SURF_DEBUG_FONTS
class surf_gl_font;
static std::list<surf_gl_font*> g_all_fonts;
#endif

surf_gl_font::surf_gl_font(surf::surf_render_interface* render_ctx,
                               surf::surf_graphics_server& graphics_server,
                               surf::surf_smile_service_ptr smile_service,
                               const FTFacePtr& content,
                               const surf_string& face_name,
                               const surf_val& face_size,
                               const surf_val& face_spacing,
                               surf_font_outline_type outlineType,
                               bool outlineSoft,
                               surf_point inner_shadow_shift) :

m_render_ctx(render_ctx),
font_face_name(face_name),
font_face_size(face_size),
font_face_spacing(face_spacing),
m_scale(0.5f),
font(NULL),
font_content(content),
m_first_render(true),
m_flags(),
m_full_advance(0),
m_render_mode()
{
    if (content)
    {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        font = new FTTextureFont(render_ctx, graphics_server, smile_service, content, font_face_size * 2,
                                 (FTOutlineType)outlineType, outlineSoft, inner_shadow_shift.x, inner_shadow_shift.y);
#endif

        common_init();
    }
#ifdef SURF_DEBUG_FONTS
    g_all_fonts.push_back(this);
#endif
}

surf_gl_font::surf_gl_font(surf::surf_render_interface* render_ctx,
             surf::surf_graphics_server& graphics_server,
             surf::surf_smile_service_ptr smile_service,
             const FTFacePtr& content,
             const surf_string& face_name,
             const surf_val& face_size,
             const surf_val& face_spacing) :
m_render_ctx(render_ctx),
font_face_name(face_name),
font_face_size(face_size),
font_face_spacing(face_spacing),
m_scale(0.5f),
font(NULL),
font_content(content),
m_first_render(true),
m_flags(),
m_full_advance(0),
m_render_mode()
{
    if (content)
    {
#ifndef SQC_OBJECT_DISABLE_DRAWING
        font = new FTTextureFont(render_ctx,
                                 graphics_server,
                                 smile_service,
                                 content,
                                 font_face_size * 2);
#endif
        
        common_init();
    }
#ifdef SURF_DEBUG_FONTS
    g_all_fonts.push_back(this);
#endif
}

surf_gl_font::~surf_gl_font()
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (font)
        delete font;
#endif
#ifdef SURF_DEBUG_FONTS
    std::list<surf_gl_font*>::iterator it = std::find(g_all_fonts.begin(),g_all_fonts.end(),this);
    sstl_assert( it!=g_all_fonts.end() );
    g_all_fonts.erase(it);
#endif
}


#ifdef SURF_DEBUG_FONTS
static void surf_gl_font::dump_all_textures()
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    surf_info() << "--------------- begin dump font textures -----------------";
    size_t cntr = 0;
    for ( std::list<surf_gl_font*>::iterator it = g_all_fonts.begin(); it!=g_all_fonts.end();++it) {
        surf_gl_font* font = *it;
        surf_info() << "--------------------------------------";
        surf_info() << "font '" << ++cntr << "'";
        if (font->font) {
            //font->font->dump_textures();
        }
     }
    surf_info() << "--------------- end dump font textures -----------------";
    sstl_assert(cntr==0);
#endif
}
#endif

int surf_gl_font::get_outline_width() const
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return font ? font->GetOutlineWidth() : 0;
#else
    return 0;
#endif
}

void surf_gl_font::common_init()
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (font && font->Error())
    {
        delete font;
        font = NULL;
    }

    if (font)
    {
        /// use hinter
        layout.SetFont(font);
    }
#endif
}

void surf_gl_font::set_layout_params(surf_size const &size, surf_draw_string_flags flags)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    switch (flags & draw_string_alignment_mask)
    {
        case draw_string_alignment_left:    layout.SetAlignment(FTGL::ALIGN_LEFT);    break;
        case draw_string_alignment_right:   layout.SetAlignment(FTGL::ALIGN_RIGHT);   break;
        case draw_string_alignment_center:  layout.SetAlignment(FTGL::ALIGN_CENTER);  break;
        case draw_string_alignment_justify: layout.SetAlignment(FTGL::ALIGN_JUSTIFY); break;
    }

    {
        // setup line spacing
        const int count_of_indexes=10;
        const int spacing_idx = (flags & draw_string_line_spacing_mask) >> draw_string_line_spacing_shift;
        if (spacing_idx<count_of_indexes) {
            static float spacing_val[count_of_indexes] = { 1.0f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.1f, 1.2f, 1.3f };
            layout.SetLineSpacing( spacing_val[spacing_idx]);
        } else {
            layout.SetLineSpacing( 1.f );
        }
    }
    
    layout.SetLineLength(size.cx / m_scale);
    
    layout.SetAlignNumerical( (flags & draw_string_align_numerical) == draw_string_align_numerical );
    
    layout.SetLiteraSpacing(get_face_size() * get_face_spacing() / m_scale );
#endif
}


surf::surf_val surf_gl_font::get_advance(const surf_string &s)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (font)
    {
        return font->Advance( (const unsigned char*)s.c_str() );
    }
#endif  ///SQC_OBJECT_DISABLE_DRAWING
    
    return 0;
}

std::pair<surf::surf_val, surf::surf_val> surf_gl_font::calc_upper_lower(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    set_layout_params(size, flags);
    
    int render_mode = 0;
    
    if((flags & draw_string_real_single_line_adjust) == draw_string_real_single_line_adjust)
        render_mode |= FTGL::RENDER_SINGLE_LINE;
    
    FTBBox box = layout.BBox((const unsigned char*)s.c_str(), render_mode, (int)s.length());
    box.Scale( m_scale );
    
    return std::pair<surf::surf_val, surf::surf_val>(box.Upper().y, box.Lower().y);
#endif
    return std::pair<surf::surf_val, surf::surf_val>(0.f, 0.f);
}

surf_size surf_gl_font::calc_size(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    set_layout_params(size, flags);

    int render_mode = 0;
    
    if((flags & draw_string_real_single_line_adjust) == draw_string_real_single_line_adjust)
        render_mode |= FTGL::RENDER_SINGLE_LINE;
    
    FTBBox box = layout.BBox((const unsigned char*)s.c_str(), render_mode, (int)s.length());
    box.Scale( m_scale );
    
    const surf_val h = box.Upper().y - box.Lower().y;

    const surf_val w = box.Upper().x - box.Lower().x + 1.5f; //// just correct for rounding
    
    return surf_size( w, h );
#else
    return surf_size();
#endif
}

surf_val surf_gl_font::calc_adjust_font_size_ratio(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    set_layout_params(size, flags);

    
    
    int render_mode = 0;
    
    if((flags & draw_string_real_single_line_adjust) == draw_string_real_single_line_adjust)
    {
        render_mode |= FTGL::RENDER_SINGLE_LINE;
    }
    
    surf_val h_ratio = 0.0f;
    FTBBox box = layout.BBox((const unsigned char*)s.c_str(), render_mode, -1, surf_point(), &h_ratio);
    box.Scale(m_scale);
    surf_val v_ratio = std::min((box.Upper().y - box.Lower().y) / size.cy, surf::surf_val(std::numeric_limits<char>::max()));

    if (v_ratio > 1.0f || h_ratio > 1.0f )
    {
        surf_val low;
        surf_val upp;
        
        // invariant is as follows:
        // upp is always a good choice, although it might be suboptimal
        // low is always unknown (but most likely an unfitting choice)
        //
        // we use a binary search to find balance between the two
        // ratio is a currently tested value, it may or maybe not a fitting
        // choice. We may also break out of the loop with wrong ratio due to
        // upp and low convergence.
        
        if (v_ratio > 1.0f && v_ratio > h_ratio)
        {
            low = 1.0f;
            upp = v_ratio;
        }
        else
        {
            low = v_ratio;
            upp = std::min(std::ceil(h_ratio), surf::surf_val(std::numeric_limits<char>::max()));
        }
        
        
        if ((flags & draw_string_tab_single_word) == draw_string_tab_single_word)
        {
            low = 1.0f;
            upp = std::numeric_limits<char>::max();
        }
        
        
        do
        {
            surf::surf_val test_ratio = 0.5f*(low + upp);

            surf_size size_of_test_ratio = surf_size(size.cx * test_ratio, size.cy * test_ratio);
            set_layout_params(size_of_test_ratio, flags);
            
            surf_val length_ratio=0.f;
            box = layout.BBox((const unsigned char*)s.c_str(), render_mode, -1, surf_point(), &length_ratio);
            box.Scale(m_scale);
            
            if ( length_ratio > 1.0f )
            {
                low = test_ratio;
            }
            else
            {
                float r = (box.Upper().y - box.Lower().y) / size_of_test_ratio.cy;
                
                if (r < 0.95f )
                {
                    upp = test_ratio;
                    if(upp - low <= 0.0001f)
                    {
                        break;
                    }
                }
                else if (r > 1.05f)
                {
                    low = test_ratio + 0.0001f;
                }
                else if (r >= 1.0f )
                {
                    low = test_ratio + 0.00005f;
                }
                else
                {
                    upp = test_ratio;
                    break;
                }
            }
        }
        while ( (upp - low) > 0.0001f );
        
        return upp;
    }
#endif
    return 1.0f;
}

void surf_gl_font::calc_truncation_params(surf_string const &s, surf_size const &size, surf_draw_string_flags flags, size_t &pos, size_t &count)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    set_layout_params(size, flags);

    FTBBox box = layout.BBox((const unsigned char*)s.c_str());
    box.Scale(m_scale);
    
    surf_val h = box.Upper().y - box.Lower().y;

    if (h > size.cy)
    {
        size_t b_low, b_upp, e_low = 0, e_upp = 0, r_pos, r_cnt, e_cnt;
        
        size_t s_size = milk::milk_keyboard_service::visual_length( s );

        switch (flags & draw_string_truncation_mask)
        {
            case draw_string_truncation_head:   b_low = 0; b_upp = 0;           e_low = 0;          e_upp = s_size; break;
            case draw_string_truncation_middle: b_low = 0; b_upp = s_size/2;    e_low = s_size/2;   e_upp = s_size; break;
            case draw_string_truncation_tail:   b_low = 0; b_upp = s_size;      e_low = 0;          e_upp = 0;      break;
            
            default:
                sstl_assert( false );
                break;
        }

        size_t o_b_upp = b_upp, o_e_upp = e_upp, p_cnt = 0;

        do
        {
            r_pos = (b_low + b_upp) / 2;
            e_cnt = (e_low + e_upp) / 2;
            r_cnt = o_e_upp - e_cnt + o_b_upp - r_pos;

            surf_string out_string(s);
            milk::milk_keyboard_service::visual_replace( out_string, r_pos, r_cnt, truncation_string );

            box = layout.BBox((const unsigned char*)out_string.c_str());
            box.Scale(m_scale);
            
            h   = box.Upper().y - box.Lower().y;

            if (r_cnt == p_cnt)
            {
                break;
            }
            else if (h > size.cy)
            {
                b_upp = r_pos;
                e_upp = e_cnt;
            }
            else
            {
                b_low = r_pos;
                e_low = e_cnt;
            }

            p_cnt = r_cnt;
        }
        while (b_low <= b_upp && e_low <= e_upp);

        pos   = r_pos;
        count = r_cnt;
    }
    else
    {
        pos   = surf_string::npos;
        count = 0;
    }
#endif
}

surf_transform surf_gl_font::apply_scale_transform(const surf_transform& tr, surf_size const &scale_size,
                                   surf_point &out_point, surf_size &out_size)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    surf_size fs = scale_size;
    if (fs.cx < 0.005f) {
        fs.cx = 1.0f;
    }

    if (fs.cy < 0.005f) {
        fs.cy = 1.0f;
    }

    surf_size rss(1 / fs.cx, 1 / fs.cy);

    surf_size size(out_size);
    surf_point point(out_point);

    out_size.cx *= rss.cx;
    out_size.cy *= rss.cy;
    out_point.x -= (out_size.cx - size.cx) / 2.0;
    out_point.y -= (out_size.cy - size.cy) / 2.0;

    return tr.translated((point.x + size.cx / 2.0f) * (1.0f - fs.cx),
                                  (point.y + size.cy / 2.0f) * (1.0f - fs.cy)).scaled(fs.cx, fs.cy);
#else
    return surf_transform();
#endif
}

surf_transform surf_gl_font::apply_adjust_size_transform(const surf_transform& tr, surf_string const &s_in, surf_point const &point,
                                         surf_size const &size, surf_draw_string_flags flags,
                                         surf_point &out_point, surf_size &out_size, surf_val& out_ratio, const surf::surf_val& full_advance)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (!font || s_in.empty())
    {
        return tr;
    }
    
    uint32_t crc = sstl::hash_string( s_in.c_str() );
    
    crc = crc32utils::crc32(crc, &size.cx, sizeof(size.cx));
    crc = crc32utils::crc32(crc, &size.cy, sizeof(size.cy));
    
    unsigned int tmp = draw_string_adjust_font_size_enabled;
    crc = crc32utils::crc32(crc, &tmp, sizeof(tmp));
    
    crc = crc32utils::crc32(crc, &full_advance, sizeof(full_advance));

    std::map<unsigned long, cached_params_union>::iterator it = cache.find(crc);
    
    surf_val ratio;

    if (it != cache.end())
    {
        // found cached value - use it
        ratio = it->second.adjust_font_size_ratio;
    }
    else
    {
        // calculate value and cache it
        ratio = calc_adjust_font_size_ratio(s_in, size, flags);
        
        cached_params_union params;
        params.adjust_font_size_ratio = ratio;
        cache[crc] = params;
    }


    out_ratio = ratio;
    
    if(! ((flags & draw_string_not_use_reverse_ratio) == draw_string_not_use_reverse_ratio) )
    {
    if (ratio > 1.0f)
    {
        surf_val reverse_ratio = 1 / ratio;
        return apply_scale_transform(tr,surf_size(reverse_ratio, reverse_ratio), out_point, out_size);
    }
    }
    return tr;
#else
    return surf_transform();
#endif
}

void surf_gl_font::begin_draw_font(surf_draw_string_flags flags,surf_color const &shadow_color, surf_size const &shadow_size)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_render_ctx->set_blend_enabled(true);
    if ((flags & draw_string_draw_shadow_mask) == draw_string_draw_shadow_enabled)
    {
        m_render_ctx->begin_shadow( shadow_color, shadow_size );
    }
    else
    {
        m_render_ctx->end_shadow();
    }
#endif
}

bool surf_gl_font::string_equal(surf_string const      &s,
                  surf_point  const      &point,
                  surf_size   const      &size,
                  surf_draw_string_flags flags,
                  surf_color  const      &color,
                  surf_color  const      &shadow_color,
                  surf_size   const      &shadow_size,
                  const surf_string&     adjusment_string,
                  const surf::surf_val&  full_advance)
{
    if (m_first_render)
    {
        m_first_render = false;
        return false;
    }

    if (m_s == s
        && m_point == point
        && m_size == size
        && m_flags == flags
        && m_color == color
        && m_shadow_color == shadow_color
        && m_shadow_size == shadow_size
        && m_adjusment_string == adjusment_string
        && m_full_advance == full_advance

        && !m_out_string.empty()
        && m_out_size != surf_size(0,0)
        && m_out_point != surf_point(0,0))
    {
        return true;
    }
    else
    {
        m_s = s;
        m_point = point;
        m_size = size;
        m_flags = flags;
        m_color = color;
        m_shadow_color = shadow_color;
        m_shadow_size = shadow_size;
        m_adjusment_string = adjusment_string;
        m_full_advance = full_advance;
    }
    return false;
}

void surf_gl_font::apply_transform(surf_context_ptr       ctx,
                     const surf_string&     s_in,
                     const surf_point&      point,
                     const surf_size&       size,
                     surf_draw_string_flags flags,
                     const surf::surf_val& full_advance,
                     surf_point& out_point,
                     surf_string& out_string,
                     surf_size& out_size,
                     surf_val& out_ratio,
                     size_t& truncation_index,
                     size_t& truncation_count
                     )
{
    const bool need_apply_adjust = (flags & draw_string_adjust_font_size_mask) == draw_string_adjust_font_size_enabled || (flags & draw_string_real_single_line_adjust);

    surf_transform tr = ctx->get_transform();

    if (need_apply_adjust)
    {
        ctx->set_transform(apply_adjust_size_transform(tr, s_in, point, size, flags, out_point, out_size, out_ratio, full_advance));
    }
    else if ((flags & draw_string_truncation_mask) != draw_string_truncation_disabled)
    {
        // search cached value
        uint32_t crc = sstl::hash_string(s_in.c_str());
        
        crc = crc32utils::crc32(crc, &size.cx, sizeof(size.cx));
        crc = crc32utils::crc32(crc, &size.cy, sizeof(size.cy));
        
        unsigned int tmp = flags & draw_string_truncation_mask;
        crc = crc32utils::crc32(crc, &tmp, sizeof(tmp));

        crc = crc32utils::crc32(crc, &full_advance, sizeof(full_advance)); //need for winphone only

        std::map<unsigned long, cached_params_union>::iterator it = cache.find(crc);


        if (it != cache.end())
        {
            // found cached value - use it
            truncation_index   = it->second.string_truncation_params.pos;
            truncation_count = it->second.string_truncation_params.count;
        }
        else
        {
            // calculate value and cache it
            calc_truncation_params(s_in, size, flags, truncation_index, truncation_count);

            cached_params_union params;
            params.string_truncation_params.pos   = truncation_index;
            params.string_truncation_params.count = truncation_count;
            cache[crc] = params;
        }

        if (truncation_index != surf_string::npos && truncation_count != 0)
        {
            milk::milk_keyboard_service::visual_replace( out_string, truncation_index, truncation_count, truncation_string );
        }
    }
}
void surf_gl_font::draw(surf_context_ptr          ctx,
                  const surf_string&        s,
                  const surf_point&         point,
                  const surf_size&          size,
                  surf_draw_string_flags    flags,
                  const surf_color&         color,
                  const surf_color&         shadow_color,
                  const surf_size&          shadow_size,
                  const surf_point&         outline_shift,
                  const surf_string&        adjustment_string,
                  surf::iface_pen_result_requester* pen_result_requester)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING

    if (font)
    {
    if(!s.empty())
    {
        
        surf_point  out_point  = point;
        surf_size   out_size   = size;
        surf_string out_string = s;
        surf_transform tr = ctx->get_transform();
        surf::surf_color ctx_color = ctx->get_color();
        ctx->set_color(color*ctx_color);
        
        begin_draw_font(flags, shadow_color*ctx_color, shadow_size);
        
        surf_val out_ratio = 1.f;
        size_t truncation_index = surf_string::npos;
        size_t truncation_count = 0;

        const surf_string& s_in = adjustment_string.empty() ? s : adjustment_string;
        const surf::surf_val& full_advance = get_advance(s_in);

        apply_transform(ctx, s_in, point, size, flags, full_advance, out_point, out_string, out_size, out_ratio, truncation_index, truncation_count);

        set_layout_params(out_size, flags);


       
        int render_mode = FTGL::RENDER_DRAW;
        if ( flags & draw_string_underlined )
        {
            render_mode |= FTGL::RENDER_UNDERLINED;
        }
        
        const bool force_single_line = (flags & draw_string_force_single_line) || (flags & draw_string_real_single_line_adjust);
        
        if (force_single_line)
            render_mode |= FTGL::RENDER_SINGLE_LINE;
        
        if (flags & draw_string_timer)
            render_mode |= FTGL::RENDER_TIMER;
        
        if (flags & draw_string_arabic)
            render_mode |= FTGL::RENDER_ARABIC;

        if (!string_equal(s, point, size, flags, color, shadow_color, shadow_size, adjustment_string, full_advance))
        {
            FTBBox udBox0 = layout.BBox((const unsigned char*)out_string.c_str(), render_mode);
            udBox0.Scale(m_scale);
            
            //тут весь текст калькулируется, который возможно займёт более одной строки, 2, 3 и более строк возможно..
            surf::surf_val upper =  udBox0.Upper().y;
            surf::surf_val lower =  udBox0.Lower().y;
            
            if((flags & draw_string_align_baseline) == draw_string_align_baseline)
            {
                //а здесь фактически лишь одна строка, так как по одной букве расчёт, чтобы сильно не прыгало по вертикали при начале ввода, пока строка всё еще одна
                //сие есть момент довольно таки тонкий :(
            
                FTBBox udBox1 = layout.BBox((const unsigned char*)"|");
                udBox1.Scale(m_scale);
                
                FTBBox udBox2 = layout.BBox((const unsigned char*)"y");
                udBox2.Scale(m_scale);

                upper = std::max( upper, udBox1.Upper().y );
                lower = std::min( lower, udBox2.Lower().y );
            }
            
            m_out_point = out_point;
            surf_point pos = out_point;
            m_out_size = out_size;
            if (!(flags & draw_string_ignore_valign))
            {
                switch (flags & draw_string_valignment_mask)
                {
                    case draw_string_valignment_top:    pos.y = (out_point.y + out_size.cy - upper); break;
                    
                    case draw_string_valignment_center: pos.y = .5f * (out_point.y + out_point.y + out_size.cy - upper - lower); break;
                        
                    case draw_string_valignment_bottom: pos.y = (out_point.y - lower); break;
                }
            }
            
            //m_scale == 0.5f для iphone960x480
            //m_scale == 1.0f для ipad1024x768
            m_pos = pos * (1.0f / m_scale );
        }
        
        

        ctx->set_transform( ctx->get_transform().scaled(m_scale));

        m_render_mode = render_mode;
        m_out_string = out_string;
        
        int calculator_default = 0;
        
        if(pen_result_requester)
        {
            if(truncation_count)
            {
                const size_t substitutor_size = milk::milk_keyboard_service::visual_length(truncation_string);
                const int caret_position = pen_result_requester->get_caret_position();
                
                if(caret_position <= truncation_index)
                {
                    //курсор левее многоточия, делать с индексами ничего не нужно, так как многоточие не повлияло на вычислитель индекса
                    //nothing to do
                }
                else if (caret_position >= truncation_index + truncation_count)
                {
                    //курсор правее многоточия, поэтому двигаем вычислитель индекса на разницу длин между подменённым и вставленным текстом - " … "
                    calculator_default = int(truncation_count - substitutor_size);
                }
                else
                {
                    //реальный курсор внутри текста скрытого многоточием, поэтому подменяем вычислителю
                    //запрошенную свыше курсор позицию на положение в концовке многоточия - " … "
                    pen_result_requester->set_reduction_position(int(substitutor_size + truncation_index));
                }
            }
        }
        
        int super_counter = calculator_default;
        
        const surf_point& outline_shift_out_ratio = outline_shift / out_ratio;
        layout.Render((const unsigned char*)out_string.c_str(), ctx_color, super_counter, pen_result_requester, render_mode, -1, m_pos + outline_shift_out_ratio);
        
        ctx->set_transform(tr);
        ctx->set_color(ctx_color);
    }
    }

    #ifdef SURF_DEBUG_FONT_RECTS
    ctx->draw_debug_rect( point, size, surf::surf_color( 0, 0, 200./255., 1. ) );
    #endif
#endif
}


//
//
//


void surf_graphics_server::reload_font(const surf_string& face_name) {
    
    font_content_map::iterator it = m_font_content_map.find( face_name );
    if (it != m_font_content_map.end()) {
        
        surf_font_content_ptr content = font_loader.load_font(face_name.c_str());
        if (!content) {
            surf_error() << "[surf_graphics_server] can't reload font: " << face_name;
        }
        
        it->second = content;
    }
    
}

surf_font_content_ptr surf_graphics_server::get_font_content( const surf_string& face_name, font_type type ) {
    
    font_content_map::iterator it = m_font_content_map.find( face_name );
    if( it != m_font_content_map.end()) {
        return it->second;
    }

    
    surf_font_content_ptr content;
    if(type == ft_bitmap) {

        content = font_loader.load_bitmap_font(face_name.c_str(),  this);
    }
    else
        content = font_loader.load_font(face_name.c_str());
    
    if (content) {
        m_font_content_map.insert( std::make_pair( face_name, content ) );
        return content;
    }
    
    return surf_font_content_ptr();

}

sstl::string surf_graphics_server::create_font_key( const surf_string& face_name, 
                                                  const surf_val& face_size ,
                                                  const surf_val& face_spacing,
                                                  surf_word stroke_size ) const  {
    std::stringstream ss;
    ss << face_name << ":" << face_size;
    
    if (face_spacing > surf::empty_val)
    {
        ss << ":g" << face_spacing;
    }
    
    if (stroke_size)
    {
        ss << ":s" << stroke_size;
    }
    return ss.str();
}

void surf_graphics_server::set_font_mapping( const surf_string& from, const surf_string& to, font_type type) {
    mapping_info info (to, type);
    m_fonts_mapping[from] = info;
}

void surf_graphics_server::reset_font_mapping( const surf_string& from ) {
    mapping_map_t::iterator it = m_fonts_mapping.find( from );
    if (it!=m_fonts_mapping.end())
        m_fonts_mapping.erase(it);
}

surf_ifont_ptr create_font_impl( surf_render_interface* render_ctx,
                                surf::surf_graphics_server& graphics_server,
                                surf::surf_smile_service_ptr smile_service,
                                const surf_font_content_ptr& content, const surf_string& face_name, const surf_val& face_size, const surf_val& face_spacing, surf_graphics_server::font_type type)
{
    if(type == surf_graphics_server::ft_bitmap) {
        surf_bitmap_font_content_ptr bcontent = sstl::dynamic_pointer_cast<surf_bitmap_font_content>(content);
        if (bcontent)
            return surf_ifont_ptr(new surf_bitmap_font(bcontent));
    } else {
        FTFacePtr ftcontent = sstl::dynamic_pointer_cast<FTFace>(content);
        if (ftcontent)
            return  surf_ifont_ptr(new surf_gl_font(render_ctx, graphics_server, smile_service, ftcontent, face_name, face_size, face_spacing));
    }
    return surf_ifont_ptr();
}

surf_font_ptr surf_graphics_server::get_cached_font(const surf_string& key) {
    surf_font_ptr   font;
    font_soft_cache_map::iterator it = m_soft_fonts_cache.find(key);
    if (it!=m_soft_fonts_cache.end()) {
        font = it->second.lock();
        for ( font_hard_cache::iterator i = m_hard_font_cahce.begin();i!=m_hard_font_cahce.end(); ++i) {
            if ( i->hold == font )  {
                i->time =  sstl::sstl_time_game.get_tick_count_msec()+surf_font_hard_cache_ttl;
                break;
            }
        }
    }
    return font;
}

surf_font_ptr surf_graphics_server::create_font(const surf_val& face_size,
                                                const surf_string& face_name_, const surf_val& face_spacing)
{
    if (face_name_.empty()) {
        surf_error() << "[render] font name is empty ";
        return m_empty_font;
    }

    const mapping_info& info = m_fonts_mapping[face_name_];
    surf_string face_name = info.mapping;
    if (face_name.empty())
        face_name = face_name_;
    
    const sstl::string& key = create_font_key( face_name, face_size, face_spacing, 0 );
    surf_font_ptr   font = get_cached_font(key);

    if (font) return font;
        
    surf_font_content_ptr font_content = get_font_content( face_name, info.type);
    if (!font_content) {
        surf_error() << "[render] not found font " << face_name;
        return m_empty_font;
    }
    
	surf_ifont_ptr impl = create_font_impl(get_render_interface(), *this, m_smile_service, font_content, face_name, face_size, face_spacing, info.type);
    
    font =  surf_font_ptr(new surf_font(impl));
    
    if (font_content) {
        m_soft_fonts_cache[key]=font;
        font_hard_cache_entry entry = { font, sstl::sstl_time_game.get_tick_count_msec()+surf_font_hard_cache_ttl };
        m_hard_font_cahce.push_back( entry );
    }
    return font;
}

static inline surf_string outline_key(surf_font_outline_type outline_type,
                               bool outline_soft) {
    surf_string key = "_o_";
    if (outline_type == surf_font_outline_type_internal) {
        key += "i_";
    } else if (outline_type == surf_font_outline_type_external_single) {
        key += "es_";
    } else if (outline_type == surf_font_outline_type_external_double) {
        key += "ed_";
    } else if (outline_type == surf_font_outline_type_external_triple) {
        key += "et_";
    }

    if (outline_soft) {
        key += "s";
    }
    return key;
}

surf_font_ptr surf_graphics_server::create_font_outline(surf_font_ptr original_font,
                                     surf_font_outline_type outline_type,
                                                        bool outline_soft)
{

    if (!original_font) return surf_font_ptr();

    const sstl::string& key = create_font_key( original_font->get_face_name(),
                                             original_font->get_face_size(), original_font->get_face_spacing(), 0 ) + outline_key(outline_type,outline_soft);

    surf_font_ptr   font = get_cached_font(key);

    if (font) return font;

    FTFacePtr ftcontent = sstl::dynamic_pointer_cast<FTFace>(original_font->get_content());
    if (!ftcontent)
        return surf_font_ptr();
    surf_ifont_ptr impl(new surf_gl_font(get_render_interface(),
                                         *this,
                                         m_smile_service,
                                         ftcontent,
                                         original_font->get_face_name(),
                                         original_font->get_face_size(), original_font->get_face_spacing(), outline_type, outline_soft, empty_point));
    font =  surf_font_ptr(new surf_font(impl));
    m_soft_fonts_cache[key]=font;
    font_hard_cache_entry entry = { font, sstl::sstl_time_game.get_tick_count_msec()+surf_font_hard_cache_ttl };
    m_hard_font_cahce.push_back( entry );
    return font;
}


surf_font_ptr surf_graphics_server::create_font_inner_shadow(surf_font_ptr font, surf_point offset)
{
    FTFacePtr ftcontent = sstl::dynamic_pointer_cast<FTFace>(font->get_content());
    if (!ftcontent)
        return surf_font_ptr();
	surf_ifont_ptr impl(new surf_gl_font( get_render_interface(),
                                         *this,
                                         m_smile_service,
                                         ftcontent, font->get_face_name(), font->get_face_size(), font->get_face_spacing(), surf_font_outline_type_internal, true, offset));
    font =  surf_font_ptr(new surf_font(impl));
    /*    m_soft_fonts_cache[key]=font;
     font_hard_cache_entry entry = { font, sstl::sstl_time_game.get_tick_count_msec()+surf_font_hard_cache_ttl };
     m_hard_font_cahce.push_back( entry );*/
    return font;
}


void    surf_graphics_server::process_fonts_cache() {
    sstl::time_mks now = sstl::sstl_time_game.get_tick_count_msec();
    for ( font_hard_cache::iterator i = m_hard_font_cahce.begin();i!=m_hard_font_cahce.end(); ) {
        if ( now > i->time ) {
            sstl::weak_ptr<surf_font> tmp = i->hold;
            i->hold.reset();
            /// check if only entry hold this font
            if ( surf_font_ptr hard = tmp.lock() ) {
                i->time = now + surf_font_hard_cache_ttl;
                i->hold = hard;
                ++i;
            } else {
                i = m_hard_font_cahce.erase( i );
            }
        } else {
            ++i;
        }
    }
}


void dump_all_fonts() {
#ifdef SURF_DEBUG_FONTS
    surf_gl_font::dump_all_textures();
#endif
}

END_NAMESPACE_SURF
