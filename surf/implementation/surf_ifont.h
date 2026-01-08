

#ifndef CityInt_surf_ifont_h
#define CityInt_surf_ifont_h

#include "surf/surf_defs.h"
#include "surf/surf_gl.h"

NAMESPACE_SURF
    
    class surf_ifont : public sstl::intrusive_ref_counter {
        
    public:
        ~surf_ifont() override {}
        virtual std::pair<surf::surf_val, surf::surf_val> calc_upper_lower(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) = 0;
        virtual surf_size calc_size(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) = 0;
        virtual surf_val calc_adjust_font_size_ratio(surf_string const &s, surf_size const &size, surf_draw_string_flags flags) = 0;
        virtual surf_val get_advance(const surf_string &s) = 0;
    
        virtual surf_transform apply_scale_transform(const surf_transform& tr,surf_size const &scale_size,
                                           surf_point &out_point, surf_size &out_size) = 0;
        
        virtual surf_transform apply_adjust_size_transform(const surf_transform& tr, surf_string const &s_in, surf_point const &point,
                                                 surf_size const &size, surf_draw_string_flags flags,
                                                 surf_point &out_point, surf_size &out_size, surf_val& out_ratio,
												 const surf::surf_val& full_advance) = 0;
        
        virtual surf_font_content_ptr get_content() const = 0;
        
        virtual void draw(surf_context_ptr ctx, const surf_string& s, const surf_point& point, const surf_size& size, surf_draw_string_flags flags, const surf_color& color = surf::empty_color, const surf_color& shadow_color = surf::empty_color, const surf_size& shadow_size = surf::empty_size, const surf_point& outline_shift = surf::empty_point, const surf_string& adjustment_string = empty_string, iface_pen_result_requester* pen_result_requester = NULL) = 0;
        
        virtual surf_val get_face_size() const = 0;
        virtual surf_val get_face_spacing() const = 0;
        
		virtual surf_string get_face_name() const = 0;
        virtual int get_outline_width() const = 0;
    };
    
END_NAMESPACE_SURF


#endif
