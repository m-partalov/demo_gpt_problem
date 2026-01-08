

#include "surf_bitmap_font.h"
#include "../surf_defs.h"
#include "FTGL/FTUnicode.h"


namespace surf {
    
    //------------------------------------------------
    surf_bitmap_font::surf_bitmap_font(const surf_bitmap_font_content_ptr& content):
	m_content(content),
	  font_face_name("bitmap_font")
    {
    }
    
    
    surf::surf_val surf_bitmap_font::get_advance(const surf_string &s)
    {
        return 0.0f;
    }

    std::pair<surf::surf_val, surf::surf_val> surf_bitmap_font::calc_upper_lower(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
    {
        return std::pair<surf::surf_val, surf::surf_val>(0.f, 0.f);
    }
    
    
    //------------------------------------------------
    surf_size surf_bitmap_font::calc_size(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
    {
        return surf_size(0, 0);
    }
    surf_val surf_bitmap_font::calc_adjust_font_size_ratio(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
    {
        return 0;
    }
    
    //------------------------------------------------
    surf_font_content_ptr  surf_bitmap_font::get_content() const
    {
        return m_content;
    }
    
    //------------------------------------------------
    const surf_rect& surf_bitmap_font::get_glyph_data(unsigned int codepoint) const
    {
        static const surf_rect INVALID_RECT;
        
        for(surf_bitmap_font_content::rect_vector_t::const_iterator i = m_content->mapping.begin();
            i != m_content->mapping.end(); ++i) {
            if((*i).first == codepoint)
                return (*i).second;
        }
        
        return INVALID_RECT;
    }
    
    //------------------------------------------------
    void surf_bitmap_font::draw(surf_context_ptr ctx, const surf_string& s, const surf_point& point, const surf_size& size, surf_draw_string_flags, const surf_color&, const surf_color&, const surf_size&, const surf_point&, const surf_string&, surf::iface_pen_result_requester*)
    {
        if(!s.empty()){
            FTUnicodeStringItr<unsigned char> ustr((const unsigned char *)s.c_str());
            FTUnicodeStringItr<unsigned char> save_ustr(ustr);
            // calc string size
            surf_size s_size;
            while(**ustr)
            {
                unsigned int codepoint = **ustr;
                ustr++;
                const surf_rect& glyph = get_glyph_data(codepoint);
                if(!glyph.is_zero()) {
                    surf_val scale_x = (float)(size.cx * s.length()) / (float)glyph.cx;
                    surf_val scale_y = size.cy / (float)glyph.cy;
                    surf_val scale = scale_x > scale_y ? scale_y : scale_x;
                    s_size.cx += glyph.cx * scale;
                    s_size.cy += glyph.cy * scale;
                }
            }

            // draw string
            surf_point offset = surf_point(point.x + (size.cx - s_size.cx) / 2, point.y + size.cy);
            ustr = save_ustr;
            while(**ustr)
            {
                unsigned int codepoint = **ustr;
                ustr++;
                //surf_info() << " codepoint " << codepoint;
                const surf_rect& glyph = get_glyph_data(codepoint);
                if(!glyph.is_zero()) {
                    surf_val scale_x = (float)(size.cx * s.length()) / (float)glyph.cx;
                    surf_val scale_y = size.cy / (float)glyph.cy;
                    surf_val scale = scale_x > scale_y ? scale_y : scale_x;
                    surf_point bottom_left(offset.x - 1, offset.y - glyph.cy * scale);
                    surf_point top_left = surf_point(offset.x - 1, offset.y );
                    surf_point top_right = surf_point(offset.x + 1 + glyph.cx * scale, offset.y );
                    surf_point bottom_right = surf_point(offset.x + 1 + glyph.cx * scale, offset.y - glyph.cy * scale);
                    const surf_rect rect_from = glyph;
                    offset.x += glyph.cx * scale + 2;
                    m_content->image->draw(ctx, top_left, bottom_left, top_right, bottom_right, rect_from, 0);
                }
            }
        }
#ifdef SURF_DEBUG_FONT_RECTS
        ctx->draw_debug_rect( point, size, surf::surf_color( 0, 0, 200./255., 1. ) );
#endif
    }}
