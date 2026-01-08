#pragma once

#include "surf/surf_gl.h"

#include "surf_ifont.h"

#ifndef SQC_OBJECT_DISABLE_DRAWING
#include "FTGL/FTFace.h"
#include "FTGL/FTGLTextureFont.h"
#include "FTGL/FTSimpleLayout.h"
#else
class FTFace : public surf::surf_font_content {};
typedef sstl::intrusive_ptr<FTFace> FTFacePtr;
#endif

NAMESPACE_SURF

class surf_gl_font : public surf_ifont
{
public:
    surf_gl_font(surf::surf_render_interface* render_ctx,
                 surf::surf_graphics_server& graphics_server,
                 surf::surf_smile_service_ptr smile_service,
                 const FTFacePtr& content,
                 const surf_string& face_name,
                 const surf_val& face_size,
                 const surf_val& face_spacing,
                 surf_font_outline_type outlineType,
                 bool outlineSoft,
                 surf_point inner_shadow_shift);

    surf_gl_font(surf::surf_render_interface* render_ctx,
                 surf::surf_graphics_server& graphics_server,
                 surf::surf_smile_service_ptr smile_service,
                 const FTFacePtr& content,
                 const surf_string& face_name,
                 const surf_val& face_size,
                 const surf_val& face_spacing);
    
    ~surf_gl_font() override;
    
    
#ifdef SURF_DEBUG_FONTS
    static void dump_all_textures();
#endif
    
    surf_val get_face_size() const override
    {
        return font_face_size;
    }
    
    surf_val get_face_spacing() const override
    {
        return font_face_spacing;
    }

    surf_string get_face_name() const override
    {
        return font_face_name;
    }
    
    surf_font_content_ptr get_content() const override
    {
        return font_content;
    }
    
    int get_outline_width() const override;

    void common_init();

    void set_layout_params(surf_size const &size, surf_draw_string_flags flags);

    
    surf::surf_val get_advance(const surf_string &s) override;
    
    std::pair<surf::surf_val, surf::surf_val> calc_upper_lower(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) override;
    
    surf_size calc_size(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) override;
    
    surf_val calc_adjust_font_size_ratio(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) override;

    void calc_truncation_params(surf_string const &s, surf_size const &size, surf_draw_string_flags flags, size_t &pos, size_t &count);

    surf_transform apply_scale_transform(const surf_transform& tr, surf_size const &scale_size,
                                         surf_point &out_point, surf_size &out_size) override;
    
    surf_transform apply_adjust_size_transform(const surf_transform& tr, surf_string const &s_in, surf_point const &point,
                                             surf_size const &size, surf_draw_string_flags flags,
                                               surf_point &out_point, surf_size &out_size, surf_val& out_ratio, const surf::surf_val& full_advance) override;

    void begin_draw_font(surf_draw_string_flags flags,surf_color const &shadow_color, surf_size const &shadow_size);

    bool string_equal(surf_string const      &s,
                      surf_point  const      &point,
                      surf_size   const      &size,
                      surf_draw_string_flags flags,
                      surf_color  const      &color,
                      surf_color  const      &shadow_color,
                      surf_size   const      &shadow_size,
                      const surf_string&     adjusment_string,
                      const surf::surf_val&  full_advance);

    void apply_transform(surf_context_ptr       ctx,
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
                         );
    void draw(surf_context_ptr          ctx,
                      const surf_string&        s,
                      const surf_point&         point,
                      const surf_size&          size,
                      surf_draw_string_flags    flags,
                      const surf_color&         color = empty_color,
                      const surf_color&         shadow_color = empty_color,
                      const surf_size&          shadow_size = empty_size,
                      const surf_point&         outline_shift = empty_point,
                      const surf_string&        adjustment_string = empty_string,
                      surf::iface_pen_result_requester* pen_result_requester = NULL
              ) override;
    
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    FTSimpleLayout& get_layout() { return layout; }
#endif
protected:
    surf_val            font_face_size;
    surf_val            font_face_spacing;
    surf_val            m_scale;
    surf_string            font_face_name;

    class FTTextureFont*             font;
#ifndef SQC_OBJECT_DISABLE_DRAWING
    FTSimpleLayout      layout;
#endif
    surf_font_content_ptr   font_content;
private:
    surf::surf_render_interface*    m_render_ctx;
    bool                            m_first_render;
    surf_string                     m_s;
    surf_point                      m_point;
    surf_point                      m_out_point;
    surf_size                       m_out_size;
    surf_size                       m_size;
    surf_draw_string_flags          m_flags;
    surf::surf_val                  m_full_advance;
    surf_color                      m_color;
    surf_string                     m_out_string;
    surf_color  m_shadow_color;
    surf_size   m_shadow_size;
    surf_point  m_pos;
    int         m_render_mode;
    surf_string m_adjusment_string;
private:
    typedef union
    {
        surf_val adjust_font_size_ratio;

        struct
        {
            size_t pos;
            size_t count;
        }
        string_truncation_params;
    }
    cached_params_union;

    std::map<unsigned long, cached_params_union> cache;
};

END_NAMESPACE_SURF

