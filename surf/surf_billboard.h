#ifndef SURF_BILLBOARD_H
#define SURF_BILLBOARD_H

#include "surf_defs.h"

NAMESPACE_SURF

/// billboard orientation
enum surf_billboard_orientation {
    billboard_orientation_static_up,
    billboard_orientation_rotate_z,
    billboard_orientation_to_camera,
    billboard_orientation_auto_shadow,
    billboard_orientation_screen,
};

/// billboard
class surf_billboard
{
public:
    explicit surf_billboard(const surf_string& name);

    /// name
    const surf_string& get_name() const { return m_name; }

     /// billboard orientation type
    void set_orientation(surf_billboard_orientation o);
    surf_billboard_orientation get_orientation() const  { return m_orientation; }

    void set_texture(const surf_image_ptr& img);
    void set_texture_impl(const surf_image_ptr& img);
    const surf_image_ptr & get_texture() const 
    {
        return m_image;
    }
    void set_image_rect( const surf_rect& rect );
    const surf_rect& get_image_rect() const { return m_image_rect; }

    void set_corner(surf_image_corner cn,const surf_point& pos);
    const surf_point& get_corner(surf_image_corner cn) const { return m_corners[cn]; }
    
    /// render
    void render(surf_context_ptr ctx, const surf_vector3& pos) const ;
    void render(surf_context_ptr ctx, const surf_vector3& pos, surf::surf_val angle, surf::surf_val scale = 1.0f) const ;
    void render(surf_context_ptr ctx, const surf_vector3& pos, const surf::surf_rect& src_rect, const surf::surf_point& offset, surf_draw_image_flags flags) const ;

    surf_val    get_pixel_ratio() const;

    surf_billboard_ptr  clone() const;
private:
    surf_string                 m_name;
    surf_billboard_orientation  m_orientation;
    surf_image_ptr              m_image;
    surf_rect                   m_image_rect;
    surf_image_corners          m_corners;

    surf_vector2                m_tex_coords[4];
    
    void calculate_tex_coords(const surf_rect& rect, surf_vector2* tex_coords, bool rotated) const ;
    void points_rotated(surf_vector3* positions, const surf_viewport* view_port, const surf_vector3 &pos,
                        float angle, float scale) const ;
    void do_render(surf_context_ptr ctx, const surf_vector3& pos, const surf_vector3* positions, const surf_vector2* texcoord) const;
};

END_NAMESPACE_SURF

#endif // SURF_BILLBOARD_H
