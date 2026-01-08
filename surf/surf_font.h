#pragma once

#include "surf_defs.h"
#include "implementation/surf_ifont.h"
#include "iface_pen_result_requester.h"

NAMESPACE_SURF

class surf_font : public surf_object {
    SSTL_DECLARE_BASIC_OBJECT(surf_font)
public:
    surf_font( surf_ifont_ptr ptr );
    ~surf_font() override;

    surf_transform apply_scale_transform(const surf_transform& tr,surf_size const &scale_size,
                                       surf_point &out_point, surf_size &out_size);

    surf_transform apply_adjust_size_transform(const surf_transform& tr,surf_string const &s_in, surf_point const &point,
                                     surf_size const &size, surf_draw_string_flags flags,
                                     surf_point &out_point, surf_size &out_size, surf_val& out_ratio, const surf::surf_val& full_advance);
    
    std::pair<surf::surf_val, surf::surf_val> calc_upper_lower(surf_string const &s, surf_size const &size, surf_draw_string_flags flags);
    surf_size calc_size(surf_string const &s, surf_size const &size, surf_draw_string_flags flags );
    surf_val calc_adjust_font_size_ratio(surf_string const &s, surf_size const &size, surf_draw_string_flags flags);
    surf::surf_val get_font_advance(const surf_string &s);
    void draw( surf_context_ptr ctx, const surf_string& s, const surf_point& point, const surf_size& size, surf_draw_string_flags flags, const surf_color& color = surf::empty_color, const surf_color& shadow_color = surf::empty_color, const surf_size& shadow_size = surf::empty_size, const surf_point& outline_shift = surf::empty_point, const surf_string& ajustment_string = surf::empty_string, surf::iface_pen_result_requester* pen_result_requester = NULL);
    surf_font_content_ptr get_content() const;
    surf_val get_face_size() const;
    surf_val get_face_spacing() const;
    surf_string get_face_name() const;
    int get_outline_width() const;
    
    const surf_ifont_ptr& get_impl() const { return impl; }
private:
    surf_ifont_ptr   impl;
};

typedef sstl::shared_ptr<surf_font> surf_font_ptr;

END_NAMESPACE_SURF
