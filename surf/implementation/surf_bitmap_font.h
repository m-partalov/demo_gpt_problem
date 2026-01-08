
#ifndef CityInt_surf_bitmap_font_h
#define CityInt_surf_bitmap_font_h

#include "surf_ifont.h"


namespace surf {

    typedef sstl::intrusive_ptr<surf_bitmap_font_content> surf_bitmap_font_content_ptr;

     
    class surf_bitmap_font : public surf_ifont {
        
    public:
        surf_bitmap_font(const surf_bitmap_font_content_ptr& content);
        
        ~surf_bitmap_font() override {}
        std::pair<surf::surf_val, surf::surf_val> calc_upper_lower(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) override;
        surf_size calc_size(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) override;
        surf_val calc_adjust_font_size_ratio(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) override;
        surf::surf_val get_advance(const surf_string &s) override;
        
        surf_transform apply_scale_transform(const surf_transform& tr,surf_size const &scale_size,
                                                     surf_point &out_point, surf_size &out_size) override{ return tr;}
        
        surf_transform apply_adjust_size_transform(const surf_transform& tr, surf_string const &s_in, surf_point const &point,
                                                 surf_size const &size, surf_draw_string_flags flags,
                                                 surf_point &out_point, surf_size &out_size, surf_val& out_ratio,
												 const surf::surf_val& full_advance) override
        { return tr;}
        
        surf_font_content_ptr get_content() const override;
        
        void draw(surf_context_ptr ctx, const surf_string& s, const surf_point& point, const surf_size& size, surf_draw_string_flags flags, const surf_color& color = surf::empty_color, const surf_color&shadow_color = surf::empty_color, const surf_size& shadow_size = surf::empty_size, const surf_point& outline_shift = surf::empty_point, const surf_string& adjustment_string = empty_string, surf::iface_pen_result_requester* pen_result_requester = NULL) override;
        
        surf_val get_face_size() const override { return empty_val; }
        surf_val get_face_spacing() const override { return empty_val; }
        
		surf_string get_face_name() const override { return font_face_name; }
        int get_outline_width() const override { return 0; }
        
    protected:
        const surf_rect& get_glyph_data(unsigned int codepoint) const;
        
    private:
        surf_bitmap_font_content_ptr  m_content;
		surf_string font_face_name;
        
    };
    
}


#endif
