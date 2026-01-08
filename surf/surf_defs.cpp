
#include "surf/surf_defs.h"
#include "surf/surf_vector3.h"
#include "surf/surf_aabb.h"
#include "surf/surf_image_info.h"

SSTL_PRIMITIVE_TYPE(surf::surf_rect)
SSTL_PRIMITIVE_TYPE(surf::surf_size)
SSTL_PRIMITIVE_TYPE(surf::surf_color)
SSTL_PRIMITIVE_TYPE(surf::surf_point)
SSTL_PRIMITIVE_TYPE(surf::surf_dpoint)
SSTL_PRIMITIVE_TYPE(surf::surf_9way_info)
SSTL_PRIMITIVE_TYPE(surf::surf_vector3)
SSTL_PRIMITIVE_TYPE(surf::surf_aabb)

// ----------------------------------------------------------------------------------------------
// global enum definitions

SSTL_BEGIN_ENUM(surf::surf_tile_flags)
SSTL_ENUM_ITEM("none", surf::tile_flag_none)
SSTL_ENUM_ITEM("horizontal", surf::tile_flag_horz)
SSTL_ENUM_ITEM("vertical", surf::tile_flag_vert)
SSTL_ENUM_ITEM("both", surf::tile_flag_both)
SSTL_END_ENUM

SSTL_BEGIN_ENUM(surf::surf_draw_string_halign_type)
SSTL_ENUM_ITEM("left", surf::draw_string_alignment_left)
SSTL_ENUM_ITEM("center", surf::draw_string_alignment_center)
SSTL_ENUM_ITEM("right", surf::draw_string_alignment_right)
SSTL_ENUM_ITEM("justify", surf::draw_string_alignment_justify)
SSTL_END_ENUM

SSTL_BEGIN_ENUM(surf::surf_draw_string_valign_type)
SSTL_ENUM_ITEM("top", surf::draw_string_valignment_top)
SSTL_ENUM_ITEM("bottom", surf::draw_string_valignment_bottom)
SSTL_ENUM_ITEM("center", surf::draw_string_valignment_center)
SSTL_END_ENUM

SSTL_BEGIN_ENUM(surf::draw_string_truncation_type)
SSTL_ENUM_ITEM("tail", surf::draw_string_truncation_tail)
SSTL_ENUM_ITEM("head", surf::draw_string_truncation_head)
SSTL_ENUM_ITEM("middle", surf::draw_string_truncation_middle)
SSTL_ENUM_ITEM("disabled", surf::draw_string_truncation_disabled)
SSTL_END_ENUM

SSTL_BEGIN_ENUM(surf::draw_string_line_spacing_type)
SSTL_ENUM_ITEM("100%", surf::draw_string_line_spacing_100_perc)
SSTL_ENUM_ITEM("40%", surf::draw_string_line_spacing_40_perc)
SSTL_ENUM_ITEM("50%", surf::draw_string_line_spacing_50_perc)
SSTL_ENUM_ITEM("60%", surf::draw_string_line_spacing_60_perc)
SSTL_ENUM_ITEM("70%", surf::draw_string_line_spacing_70_perc)
SSTL_ENUM_ITEM("80%", surf::draw_string_line_spacing_80_perc)
SSTL_ENUM_ITEM("90%", surf::draw_string_line_spacing_90_perc)
SSTL_ENUM_ITEM("110%", surf::draw_string_line_spacing_110_perc)
SSTL_ENUM_ITEM("120%", surf::draw_string_line_spacing_120_perc)
SSTL_ENUM_ITEM("130%", surf::draw_string_line_spacing_130_perc)
SSTL_END_ENUM

SSTL_BEGIN_ENUM(surf::surf_brush_blend_)
SSTL_ENUM_ITEM("surf_brush_mode_unknown", surf::surf_brush_mode_unknown)
SSTL_ENUM_ITEM("surf_brush_mode_mask_alpha", surf::surf_brush_mode_mask_alpha)
SSTL_ENUM_ITEM("surf_brush_mode_multiply", surf::surf_brush_mode_multiply)
SSTL_ENUM_ITEM("surf_brush_mode_additive", surf::surf_brush_mode_additive)
SSTL_ENUM_ITEM("surf_brush_mode_overlay", surf::surf_brush_mode_overlay)
SSTL_ENUM_ITEM("surf_brush_mode_mask_inv_alpha", surf::surf_brush_mode_mask_inv_alpha)
SSTL_ENUM_ITEM("surf_brush_mode_custom", surf::surf_brush_mode_custom)

SSTL_ENUM_ITEM("surf_brush_mode_rotate", surf::surf_brush_mode_rotate)
//SSTL_ENUM_ITEM("surf_brush_mode_draw_to_target", surf::surf_brush_mode_draw_to_target)
SSTL_ENUM_ITEM("surf_brush_mode_mirror_vertical", surf::surf_brush_mode_mirror_vertical)

SSTL_ENUM_ITEM("surf_brush_mode_unit_offset", surf::surf_brush_mode_unit_offset)
SSTL_ENUM_ITEM("surf_brush_mode_unit_mask", surf::surf_brush_mode_unit_mask)
SSTL_END_ENUM

SSTL_BEGIN_ENUM(surf::surf_9way_source_type)
SSTL_ENUM_ITEM("fully", surf::source_type_fully)
SSTL_ENUM_ITEM("left_half", surf::source_type_left_half)
SSTL_ENUM_ITEM("right_half", surf::source_type_right_half)
SSTL_ENUM_ITEM("left_right_half", surf::source_type_left_right_half)
SSTL_ENUM_ITEM("top_half", surf::source_type_top_half)
SSTL_ENUM_ITEM("bottom_half", surf::source_type_bottom_half)
SSTL_ENUM_ITEM("top_bottom_half", surf::source_type_top_bottom_half)
SSTL_END_ENUM

SSTL_BEGIN_ENUM(surf::surf_blend_type)
SSTL_ENUM_ITEM("premultiplied", surf::surf_blend_premultiplied)
SSTL_ENUM_ITEM("alpha", surf::surf_blend_alpha)
SSTL_ENUM_ITEM("alpha_additive", surf::surf_blend_alpha_additive)
SSTL_ENUM_ITEM("disabled", surf::surf_blend_disabled)
SSTL_END_ENUM

NAMESPACE_SURF

 const surf_dword surf_brush_blend_mask = 0xff;
 const surf_color empty_color;
 const surf_val empty_val(0);
 const surf_point empty_point(0,0);
 const surf_size empty_size(0,0);
 const surf_string empty_string;

 const surf_color surf_color::white = surf_color(1.0f, 1.0f, 1.0f, 1.0f);
 const surf_color surf_color::gray = surf_color(0.5f, 0.5f, 0.5f, 1.0f);
 const surf_color surf_color::black = surf_color();
 const surf_color surf_color::red = surf_color(1.0f, 0.0f, 0.0f, 1.0f);
 const surf_color surf_color::green = surf_color(0.0f, 1.0f, 0.0f, 1.0f);
 const surf_color surf_color::blue = surf_color(0.0f, 0.0f, 1.0f, 1.0f);
 const surf_color surf_color::whiteTransparent = surf_color(1.0f, 1.0f, 1.0f, 0.0f);
 const surf_color surf_color::blackTransparent = surf_color(0.0f, 0.0f, 0.0f, 0.0f);

 const int outline_font_width_space_reserve = 4;

int get_format_bytes_per_pixel(surf_pixel_format fmt) {
    switch (fmt) {
        case surf_pixel_format_rgba8:
        case surf_pixel_format_rgba8_direct:
        case surf_pixel_format_rgbx8:
            return 4;
        case surf_pixel_format_rgb8:
            return 3;
        case surf_pixel_format_rgba4:
        case surf_pixel_format_rgb565:
            return 2;
        case surf_pixel_format_a8:
            return 1;
        default:
            break;
    }
    return 0;
}
bool is_format_reduced(surf_pixel_format fmt) {
    switch (fmt) {
        case surf_pixel_format_rgba4:
        case surf_pixel_format_rgb565:
            return true;
        default:
            break;
    }
    return false;
}
bool is_format_have_alpha(surf_pixel_format fmt) {
    switch (fmt) {
        case surf_pixel_format_rgba8:
        case surf_pixel_format_rgba8_direct:
        case surf_pixel_format_rgba4:
        case surf_pixel_format_a8:
            return true;
        default:
            break;
    }
    return false;
}

void surf_image_info::assign_data( const surf::surf_byte* data, size_t size ) {
    m_data.reset(new sstl::sstl_temp_buffer());
    m_data->assign(data, size );
}

size_t get_compressed_size(surf_compressed_texture_format format, const surf_nsize& size,surf_pixel_format pixel_format) {
    switch (format) {
        case surf_compressed_texture_PVRTC_2: {
            return ( std::max(size.cx, 16) * std::max(size.cy, 8) * 2 + 7) / 8;
        } break;
        case surf_compressed_texture_PVRTC_4: {
            return ( std::max(size.cx, 8) * std::max(size.cy, 8) * 4 + 7) / 8;
        } break;
        case surf_compressed_texture_ETC1: {
            return ( std::max(size.cx, 4) * std::max(size.cy, 4) * 8 ) / 16;
        } break;
        case     surf_compressed_texture_PVRTC2_2: {
            return std::ceil((float)size.cx / 8.0f) * std::ceil((float)size.cy / 4.0f) * 8.0f;
        } break;
        case surf_compressed_texture_PVRTC2_4: {
            return std::ceil((float)size.cx / 4.0f) * std::ceil((float)size.cy / 4.0f) * 8.0f;
        } break;
        case surf_compressed_texture_ATC_interpolated:
        case surf_compressed_texture_ATC: {
            if (pixel_format == surf_pixel_format_rgb8) {
                return std::ceil((float)size.cx / 4.0f) * std::ceil((float)size.cy / 4.0f) * 8.0f;
            } else {
                return std::ceil((float)size.cx / 4.0f) * std::ceil((float)size.cy / 4.0f) * 16.0f;
            }
        } break;
        case surf_compressed_texture_DXT1:
            return std::max(size.cx / 4,1) * std::max(size.cy / 4,1) * 8;
        case surf_compressed_texture_DXT5:
            return std::max(size.cx / 4,1) * std::max(size.cy / 4,1) * 16;
            
        default:
            sstl_assert(false && "unexpected format");
            break;
    }
    return 0;
}


surf_color::surf_color( surf_val rr, surf_val gg, surf_val bb, surf_val aa )
: r( rr )
, g( gg )
, b( bb )
, a( aa )
{
//    sstl_assert( (is_less(r, 0.f) || is_more(r, 1.f) ) ? false : true);
//    sstl_assert( (is_less(g, 0.f) || is_more(g, 1.f) ) ? false : true);
//    sstl_assert( (is_less(b, 0.f) || is_more(b, 1.f) ) ? false : true);
//    sstl_assert( (is_less(a, 0.f) || is_more(a, 1.f) ) ? false : true);
}

END_NAMESPACE_SURF
