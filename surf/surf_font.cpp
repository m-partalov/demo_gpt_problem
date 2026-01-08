#include "surf_font.h"
#include "surf_context.h"

NAMESPACE_SURF

//
// surf_font
//
SSTL_BEGIN_BASIC_OBJECT(surf_font)
SSTL_PROPERTY_RO("size", get_face_size)
SSTL_END_OBJECT()

//
//
//
surf_font::surf_font( surf_ifont_ptr p )
    :impl(p)
{
}

surf_font::~surf_font()
{
}


surf::surf_val surf_font::get_font_advance(const surf_string &s)
{
    return impl ? impl->get_advance(s) : 0.0f;
}

std::pair<surf::surf_val, surf::surf_val> surf_font::calc_upper_lower(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
{
    return impl ? impl->calc_upper_lower(s, size, flags) : std::pair<surf::surf_val, surf::surf_val>(0.f, 0.f);
}


surf_size surf_font::calc_size(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
{
    return impl ? impl->calc_size(s, size, flags) : surf_size();
}

surf_val surf_font::calc_adjust_font_size_ratio(surf_string const &s, surf_size const &size, surf_draw_string_flags flags)
{
    return impl ? impl->calc_adjust_font_size_ratio(s, size, flags) : 0;
}
surf_transform surf_font::apply_scale_transform(const surf_transform& tr,surf_size const &scale_size,
                                   surf_point &out_point, surf_size &out_size)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl ? impl->apply_scale_transform(tr,scale_size, out_point, out_size) : tr;
#endif
    return tr;
}

surf_transform surf_font::apply_adjust_size_transform(const surf_transform& tr, surf_string const &s_in, surf_point const &point,
                                            surf_size const &size, surf_draw_string_flags flags,
                                            surf_point &out_point, surf_size &out_size, surf_val& out_ratio, const surf::surf_val& full_advance)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    return impl ? impl->apply_adjust_size_transform(tr, s_in, point, size, flags, out_point, out_size, out_ratio, full_advance) : tr;
#endif
    return tr;
}

void surf_font::draw(surf_context_ptr ctx, const surf_string& text, const surf_point& point, const surf_size& size, surf_draw_string_flags flags, const surf_color& color, const surf_color& shadow_color, const surf_size& shadow_size, const surf_point& outline_shift, const surf_string& ajustment_string, surf::iface_pen_result_requester* pen_result_requester)
{
    if (!impl)
        return;
#ifndef SQC_OBJECT_DISABLE_DRAWING
    ctx->reset_to_2d();
   

 
    impl->draw(ctx, text, point, size, flags, color, shadow_color, shadow_size, outline_shift, ajustment_string, pen_result_requester);

    
#endif
}

surf_font_content_ptr surf_font::get_content() const
{
    return impl ? impl->get_content() : surf_font_content_ptr();
    
}

surf::surf_val surf_font::get_face_size() const
{
    return impl ? impl->get_face_size() : surf::empty_val;
}

surf::surf_val surf_font::get_face_spacing() const
{
    return impl ? impl->get_face_spacing() : surf::empty_val;
}

static const surf_string null_face_name = "nil";

surf_string surf_font::get_face_name() const
{
    return impl ? impl->get_face_name() : null_face_name;
}

int surf_font::get_outline_width() const
{
    return impl ? impl->get_outline_width() : 0;
}

END_NAMESPACE_SURF
