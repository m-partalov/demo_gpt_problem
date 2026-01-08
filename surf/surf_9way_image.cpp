#include "surf_9way_image.h"
#include "surf_gl.h"

NAMESPACE_SURF

surf_9way_image::surf_9way_image()
{
}

const surf_nsize surf_9way_image::get_corners_size() const
{
    if (!image_corners) return surf_nsize();
        return image_corners->get_size();
}

bool surf_9way_image::create(const surf_string& resource_id, surf_9way_info const& nfo, surf::surf_graphics_server& graphics_server)
{
    set_info(nfo);
    
    image_corners = graphics_server.create_image( resource_id );
    
    if( !image_corners ) {
        return false;
    }
  	
    return true;
}

void surf_9way_image::draw_impl( surf_context_ptr ctx, const surf_9way_info& info, surf_rect const &rect, const surf_nrect& rect_from, const surf_rect& gap )
{
    if( !image_corners ) {
        return;
    }
    
    const surf_npoint& point_from = rect_from.square() > 0 ? rect_from.pos() : surf_npoint(0, 0);
    const surf_nsize& size_from = rect_from.square() > 0 ? rect_from.size() : get_corners_size();
    
    surf_val top_h = info.offset_top;
    surf_val bottom_h = info.offset_bottom;
    surf_val left_w = info.offset_left;
    surf_val right_w = info.offset_right;

    surf_val center_w = rect.cx - left_w - right_w;
    if (center_w<0) {
        surf_val dw = left_w + right_w;
        center_w = 0;
        left_w = left_w * rect.cx / dw;
        right_w = right_w * rect.cx / dw;
    }
    surf_val center_h = rect.cy - top_h - bottom_h;
    if (center_h<0) {
        surf_val dh = bottom_h + top_h;
        center_h = 0;
        top_h = top_h * rect.cy / dh;
        bottom_h = bottom_h * rect.cy / dh;
    }

    // bottom-left
	if ( (info.offset_left > 0) && (info.offset_bottom > 0) ) {
		image_corners->draw( ctx, 
                        surf::surf_rect( rect.x, rect.y, left_w, bottom_h),
                        surf::surf_rect( point_from.x + 0, point_from.y + size_from.cy - info.offset_bottom, info.offset_left, info.offset_bottom ),
                        surf::tile_flag_none );
	}
    
    // bottom-right
	if ( (info.offset_right > 0) && (info.offset_bottom > 0) ) {
		image_corners->draw( ctx, 
                        surf::surf_rect( rect.x + rect.cx - right_w, rect.y, right_w, bottom_h),
                        surf::surf_rect( point_from.x + size_from.cx-info.offset_right, point_from.y + size_from.cy - info.offset_bottom, info.offset_right, info.offset_bottom ),
                        surf::tile_flag_none );
	}
    // top-left
	if ( (info.offset_left > 0) && (info.offset_top > 0) ) {
		image_corners->draw( ctx, 
                        surf::surf_rect( rect.x, rect.y + rect.cy - top_h, left_w, top_h),
                        surf::surf_rect( point_from.x + 0, point_from.y + 0, info.offset_left, info.offset_top ),
                        surf::tile_flag_none );
	}
    // top-right
	if ( (info.offset_right > 0) && (info.offset_top > 0) ) {
		image_corners->draw( ctx, 
                        surf::surf_rect( rect.x + rect.cx - right_w, rect.y + rect.cy - top_h, right_w, top_h),
                        surf::surf_rect( point_from.x + size_from.cx - info.offset_right, point_from.y + 0, info.offset_right, info.offset_top ),
                        surf::tile_flag_none );
	}
    bool h = info.tile_flag & tile_flag_horz;
    bool v = info.tile_flag & tile_flag_vert;
    

    surf_val tile_center_w = size_from.cx - info.offset_left - info.offset_right;
    surf_val tile_center_h = size_from.cy - info.offset_top - info.offset_bottom;
    
    /// left
    if (!v && info.offset_left>0 && center_h>0) {
        image_corners->draw( ctx, 
                            surf::surf_rect( rect.x, rect.y+bottom_h, left_w, center_h ),
                            surf::surf_rect( point_from.x + 0, point_from.y + info.offset_top, info.offset_left, tile_center_h ),
                            surf::tile_flag_none );
    }
    /// right
    if (!v && info.offset_right>0 && center_h>0) {
        image_corners->draw( ctx, 
                            surf::surf_rect( rect.x+rect.cx - right_w, rect.y+bottom_h, right_w, center_h ),
                            surf::surf_rect( point_from.x + size_from.cx - info.offset_right, point_from.y + info.offset_top, info.offset_right, tile_center_h ),
                            surf::tile_flag_none );
    }
    /// top
    if (!h && info.offset_top>0 && center_w>0) {
        
        surf::surf_rect rect_from( point_from.x + info.offset_left, point_from.y + 0, tile_center_w, info.offset_top );
        
        if (gap.x > 0.0f || gap.cx > 0.0f) {
			surf::surf_rect rect_to1(rect.x + left_w, rect.y + rect.cy - top_h, gap.x, top_h);
			surf::surf_rect rect_to2(rect.x + left_w + gap.x + gap.cx, rect.y + rect.cy - top_h, center_w - gap.x - gap.cx, top_h);

			image_corners->draw(ctx, rect_to1, rect_from, surf::tile_flag_none);
			image_corners->draw(ctx, rect_to2, rect_from, surf::tile_flag_none);

		}
		else {
			surf::surf_rect rect_to(rect.x + left_w, rect.y + rect.cy - top_h, center_w, top_h);
			image_corners->draw(ctx, rect_to, rect_from, surf::tile_flag_none);
		}
    }
    /// bottom
    if (!h && info.offset_bottom>0 && center_w>0) {
        image_corners->draw( ctx, 
                            surf::surf_rect( rect.x+left_w, rect.y, center_w, bottom_h ),
                            surf::surf_rect( point_from.x + info.offset_left, point_from.y + size_from.cy - info.offset_bottom, tile_center_w, info.offset_bottom ),
                            surf::tile_flag_none );
    }
    // center
    if ( !h && !v && info.draw_center && center_w>0 && center_h>0 ) {
        image_corners->draw( ctx, 
                            surf::surf_rect( rect.x+left_w, rect.y+bottom_h, center_w, center_h ),
                            surf::surf_rect( point_from.x + info.offset_left, point_from.y + info.offset_top, tile_center_w, tile_center_h ),
                            surf::tile_flag_none );
    }
    
    if ( v )
    {
        surf_val y = rect.y+bottom_h;
        surf_val height = center_h;
        surf_val to_y = y + height;
        /// tile height
        surf_val th = tile_center_h;
        while ( y < to_y ) {
            if ( height < th ) {
                th = height;
            }
            if (th<0.1f) break;
            if ( info.offset_left>0 ) {
                image_corners->draw( ctx, 
                                        surf::surf_rect( rect.x, y, left_w, th ),
                                        surf::surf_rect( point_from.x + 0, point_from.y + size_from.cy - info.offset_bottom - th, info.offset_left, th ),
                                        surf::tile_flag_none );
            }
            
            if (!h && info.draw_center) {
                image_corners->draw( ctx, 
                                    surf::surf_rect( rect.x+left_w, y, center_w, th ),
                                    surf::surf_rect( point_from.x + info.offset_left, point_from.y + size_from.cy - info.offset_bottom - th, tile_center_w, th ),
                                    surf::tile_flag_none );
            } else if ( h && info.draw_center ) {
                surf_val x = rect.x+left_w;
                surf_val width = center_w;
                surf_val to_x = x + width;
                /// tile width
                surf_val tw = tile_center_w;
                while ( x < to_x ) {
                    if ( width < tw ) {
                        tw = width;
                    }
                    if (tw<0.1f) break;
                    image_corners->draw( ctx, 
                                        surf::surf_rect( x, y, tw, th ), 
                                        surf::surf_rect( point_from.x + info.offset_left, point_from.y + size_from.cy - info.offset_bottom - th, tw, th ),
                                        surf::tile_flag_none );
                    x+=tw;
                    width-=tw;
                }
            }
            
            if ( info.offset_right>0 ) {
                image_corners->draw( ctx, 
                                    surf::surf_rect( rect.x+rect.cx-right_w, y, right_w, th ),
                                    surf::surf_rect( point_from.x + size_from.cx - info.offset_right, point_from.y + size_from.cy - info.offset_bottom - th, info.offset_right, th ),
                                    surf::tile_flag_none );
            }  
            
            
            y+=th;
            height-=th;
        }
    }
    
    if ( h )
    {
        surf_val x = rect.x+left_w;
        surf_val width = center_w;
        surf_val to_x = x + width;
        /// tile width
        surf_val tw = tile_center_w;
        while ( x < to_x ) {
            if ( width < tw ) {
                tw = width;
            }
            if (tw<0.1f) break;
            if ( info.offset_top>0 ) {
                image_corners->draw( ctx, 
                                    surf::surf_rect( x, rect.y+rect.cy-top_h, tw, top_h ),
                                    surf::surf_rect( point_from.x + info.offset_left, point_from.y + 0, tw, info.offset_top ),
                                    surf::tile_flag_none );
            }
            if (!v && info.draw_center) {
                image_corners->draw( ctx, 
                                    surf::surf_rect( x, rect.y+bottom_h, tw, center_h ),
                                    surf::surf_rect( point_from.x + info.offset_left, point_from.y + info.offset_top, tw, tile_center_h ),
                                    surf::tile_flag_none );
            }
            if ( info.offset_bottom>0 ) {
                image_corners->draw( ctx, 
                                    surf::surf_rect( x, rect.y, tw, bottom_h ),
                                    surf::surf_rect( point_from.x + info.offset_left, point_from.y + size_from.cy - info.offset_bottom, tw, info.offset_bottom ),
                                    surf::tile_flag_none );
            }  
            x+=tw;
            width-=tw;
        }
    }
}

void surf_9way_image::draw( surf::surf_context_ptr ctx, surf::surf_rect const &rect )
{
    draw_impl(ctx, m_info, rect, surf_nrect(), surf_rect());
}

void surf_9way_image::draw( surf_context_ptr ctx, surf_rect const &rect, const surf_rect& gap )
{
    draw_impl(ctx, m_info, rect, surf_nrect(), gap);
}

void surf_9way_image::draw( surf_context_ptr ctx, surf_rect const &rect, surf_9way_source_type source_type)
{
    switch(source_type)
    {
        case source_type_fully:
        {
            draw_impl(ctx, m_info, rect, surf_nrect(), surf_rect());
        }
        break;
            
        case source_type_left_half:
        {
            surf_9way_info info = m_info;
            
            
            const surf_nsize& old_size = get_corners_size();
            surf_nsize new_size(old_size.cx-info.offset_right, old_size.cy);
            surf_nrect rect_from(0, 0, new_size.cx, new_size.cy);
            
            info.offset_right=0;
            draw_impl(ctx, info, rect, rect_from, surf_rect());
        }
        break;
    
        case source_type_right_half:
        {
            surf_9way_info info = m_info;
            
            
            const surf_nsize& old_size = get_corners_size();
            surf_nsize new_size(old_size.cx-info.offset_left, old_size.cy);
            surf_nrect rect_from(old_size.cx-new_size.cx, 0, new_size.cx, new_size.cy);
            
            info.offset_left=0;
            draw_impl(ctx, info, rect, rect_from, surf_rect());
        }
        break;

        case source_type_left_right_half:
        {
            surf_9way_info info = m_info;


            const surf_nsize& old_size = get_corners_size();
            surf_nsize new_size(old_size.cx-info.offset_left-info.offset_right, old_size.cy);
            surf_nrect rect_from(info.offset_left, 0, new_size.cx, new_size.cy);

            info.offset_left=0;
            info.offset_right=0;
            draw_impl(ctx, info, rect, rect_from, surf_rect());
        }
        break;
            
            
        case source_type_top_half:
        {
            surf_9way_info info = m_info;
            
            
            const surf_nsize& old_size = get_corners_size();
            surf_nsize new_size(old_size.cx, old_size.cy-info.offset_bottom);
            surf_nrect rect_from(0, 0, new_size.cx, new_size.cy);
            
            info.offset_bottom=0;
            draw_impl(ctx, info, rect, rect_from, surf_rect());
        }
        break;
            
        case source_type_bottom_half:
        {
            surf_9way_info info = m_info;
            
            
            const surf_nsize& old_size = get_corners_size();
            surf_nsize new_size(old_size.cx, old_size.cy-info.offset_top);
            surf_nrect rect_from(0, old_size.cy-new_size.cy, new_size.cx, new_size.cy);
            
            info.offset_top=0;
            draw_impl(ctx, info, rect, rect_from, surf_rect());
        }
        break;

        case source_type_top_bottom_half:
        {
            surf_9way_info info = m_info;


            const surf_nsize& old_size = get_corners_size();
            surf_nsize new_size(old_size.cx, old_size.cy-info.offset_bottom-info.offset_top);
            surf_nrect rect_from(0, info.offset_bottom, new_size.cx, new_size.cy);

            info.offset_bottom=0;
            info.offset_top=0;
            draw_impl(ctx, info, rect, rect_from, surf_rect());
        }
        break;
    }
}

int surf_9way_image::get_offset_left() const {
    return get_info().offset_left;
}

int surf_9way_image::get_offset_top() const {
    return get_info().offset_top;
}

int surf_9way_image::get_offset_right() const {
    return get_info().offset_right;
}

int surf_9way_image::get_offset_bottom() const {
    return get_info().offset_bottom;
}

const surf_9way_info& surf_9way_image::get_info() const {
    return m_info;
}

void surf_9way_image::set_info(const surf_9way_info& info) {
    m_info=info;
}

void surf_9way_image::set_image_corners(surf_image_ptr _image) {
    image_corners = _image;
}

surf_image_ptr surf_9way_image::get_image_corners() {
    return image_corners;
}

surf_string surf_9way_image::get_name() {
	if (image_corners) return image_corners->get_name();
	return surf_string();
}

END_NAMESPACE_SURF
