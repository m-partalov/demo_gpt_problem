#include "surf_billboard.h"
#include "surf_gl.h"
#include "surf_3d_camera.h"
#include "math.h"

#ifndef SQC_OBJECT_DISABLE_DRAWING
#include "implementation/surf_gl_image.h"
#endif

NAMESPACE_SURF


surf_billboard::surf_billboard(const surf::surf_string &name) : m_name(name),
    m_orientation(billboard_orientation_static_up)
{
}

void surf_billboard::set_orientation(surf_billboard_orientation o)
{
    m_orientation = o;
}

void surf_billboard::set_texture(const surf_image_ptr &img)
{
#ifndef SQC_OBJECT_DISABLE_DRAWING
    m_image = img;
    if (img) {
        m_image_rect = surf_rect(surf_point(0,0),surf_size(img->get_size()));
        calculate_tex_coords(m_image_rect,m_tex_coords,false);
    }
#endif
}

void surf_billboard::set_texture_impl(const surf_image_ptr &img)
{
    if (m_image!=img) {
        m_image = img;
        if (img) {
            calculate_tex_coords(m_image_rect,m_tex_coords,false);
        }
    }
}

void surf_billboard::set_image_rect(const surf_rect &rect)
{
    m_image_rect = rect;
    calculate_tex_coords(m_image_rect,m_tex_coords,false);
}

void surf_billboard::set_corner(surf_image_corner cn, const surf_point &pos)
{
    m_corners[size_t(cn)] = pos;
}

surf_val    surf_billboard::get_pixel_ratio() const {
    surf_val r_len = (m_corners[surf_image_corner_top_right] - m_corners[surf_image_corner_bottom_left]).length();
    surf_val t_len = (m_image_rect.top_right() - m_image_rect.bottom_left()).length();
    return t_len / r_len;
}

surf_billboard_ptr surf_billboard::clone() const
{
    surf_billboard_ptr res = sstl::make_shared<surf_billboard>(*this);
    return res;
}

static const size_t tex_map_normal[4] = {0,1,2,3};
static const size_t tex_map_rotated[4] = {1,3,0,2};

//float coordinates[8] = { 0 xl, yt, 1 xl, yb, 2 xr, yt, 3 xr, yb };

//if( rotate )
//{
//    coordinates[0] = xr;0 2
//    coordinates[1] = yt;
//    coordinates[2] = xl;1 0
//    coordinates[3] = yt;
//    coordinates[4] = xr;2 3
//    coordinates[5] = yb;
//    coordinates[6] = xl;3 1
//    coordinates[7] = yb;
//}

void surf_billboard::calculate_tex_coords(const surf_rect& rect, surf_vector2* tex_coords, bool rotated) const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (m_image)
    {

        const size_t* remap = rotated ? tex_map_rotated : tex_map_normal;
        surf_val invw = 1.0f / (m_image->impl->scale() * m_image->impl->get_raw_size().cx);
        surf_val invh = 1.0f / (m_image->impl->scale() * m_image->impl->get_raw_size().cy);

        tex_coords[remap[0]] = rect.bottom_left() * surf::surf_point(invw,invh);
        tex_coords[remap[1]] = rect.top_left() * surf::surf_point(invw,invh);
        tex_coords[remap[2]] = rect.bottom_right() * surf::surf_point(invw,invh);
        tex_coords[remap[3]] = rect.top_right() * surf::surf_point(invw,invh);
        
        if (m_image->impl->get_inverted_vertical()) {
            tex_coords[0].y = 1.0f - tex_coords[0].y;
            tex_coords[1].y = 1.0f - tex_coords[1].y;
            tex_coords[2].y = 1.0f - tex_coords[2].y;
            tex_coords[3].y = 1.0f - tex_coords[3].y;
        }
    }
#endif
}


void surf_billboard::points_rotated(surf_vector3* positions, const surf_viewport* view_port, const surf_vector3 &pos, float angle, float scale) const {
    surf::surf_val cosinus = cosf(angle);// * scale;
    surf::surf_val sinus = sinf(angle);// * scale;
    
    switch (m_orientation) {
        case billboard_orientation_auto_shadow:
        case billboard_orientation_static_up:
        {
            for (size_t i = 0; i < 4; ++i)
                positions[i] = pos+surf_vector3(m_corners[i].x * cosinus - m_corners[i].y * sinus ,m_corners[i].x * sinus + m_corners[i].y * cosinus,0) * scale;
            break;
        }
        case billboard_orientation_rotate_z: {
            if (!view_port) {
                /// 2d hack
                static const surf_vector3 z_dir_i (0.0, 0.0, 1.0);
                
                static const surf_vector3 x_dir_i = surf_vector3::rotate(surf_vector3(1.0, 0.0, 0.0),-M_PI/2,z_dir_i);
                static const surf_vector3 y_dir_i = surf_vector3::rotate(surf_vector3(0.0, 1.0, 0.0),-M_PI/2,z_dir_i);
                
                
                surf_vector3 x_dir = surf_vector3::rotate(x_dir_i, angle, y_dir_i);
                surf_vector3 z_dir = surf_vector3::rotate(z_dir_i, angle, y_dir_i);
                
                for (size_t i = 0; i < 4; ++i)
                    positions[i] = pos + (x_dir * m_corners[i].x + z_dir * m_corners[i].y) * scale;
            } else {
                surf_vector3 x_dir = view_port->camX;
                surf_vector3 y_dir = view_port->camZ;
                surf_vector3 z_dir (0.0, 0.0, 1.0);

                x_dir = surf_vector3::rotate(x_dir, angle, y_dir);
                z_dir = surf_vector3::rotate(z_dir, angle, y_dir);

                for (size_t i = 0; i < 4; ++i)
                    positions[i] = pos + (x_dir * m_corners[i].x + z_dir * m_corners[i].y) * scale;
            }
        }    break;

    case billboard_orientation_to_camera: {
        if (!view_port) {
            /// 2d hack
            static const surf_vector3 z_dir_i (0.0, 0.0, 1.0);

            static const surf_vector3 x_dir_i = surf_vector3::rotate(surf_vector3(1.0, 0.0, 0.0),-M_PI/2,z_dir_i);
            static const surf_vector3 y_dir_i = surf_vector3::rotate(surf_vector3(0.0, 1.0, 0.0),-M_PI/2,z_dir_i);


            surf_vector3 x_dir = surf_vector3::rotate(x_dir_i, angle, y_dir_i);
            surf_vector3 z_dir = surf_vector3::rotate(z_dir_i, angle, y_dir_i);

            for (size_t i = 0; i < 4; ++i)
                positions[i] = pos + (x_dir * m_corners[i].x + z_dir * m_corners[i].y) * scale;
        } else {
            surf_vector3 x_dir = view_port->camX;
            //surf_vector3 y_dir = view_port->camZ;
            surf_vector3 z_dir = view_port->camY;

            //x_dir = surf_vector3::rotate(x_dir, angle, y_dir);
            //z_dir = surf_vector3::rotate(z_dir, angle, y_dir);

            for (size_t i = 0; i < 4; ++i)
                positions[i] = pos + (x_dir * m_corners[i].x + z_dir * m_corners[i].y) * scale;
        }
    }    break;

    case billboard_orientation_screen: {
        if (!view_port) {
            /// 2d hack
            static const surf_vector3 z_dir_i (0.0, 0.0, 1.0);

            static const surf_vector3 x_dir_i = surf_vector3::rotate(surf_vector3(1.0, 0.0, 0.0),-M_PI/2,z_dir_i);
            static const surf_vector3 y_dir_i = surf_vector3::rotate(surf_vector3(0.0, 1.0, 0.0),-M_PI/2,z_dir_i);


            surf_vector3 x_dir = surf_vector3::rotate(x_dir_i, angle, y_dir_i);
            surf_vector3 z_dir = surf_vector3::rotate(z_dir_i, angle, y_dir_i);

            for (size_t i = 0; i < 4; ++i)
                positions[i] = pos + (x_dir * m_corners[i].x + z_dir * m_corners[i].y) * scale;
        } else {
            surf_vector3 x_dir = view_port->camX;
            //surf_vector3 y_dir = view_port->camZ;
            surf_vector3 z_dir = view_port->camY;

            //x_dir = surf_vector3::rotate(x_dir, angle, y_dir);
            //z_dir = surf_vector3::rotate(z_dir, angle, y_dir);

            for (size_t i = 0; i < 4; ++i)
                positions[i] = pos + (x_dir * m_corners[i].x + z_dir * m_corners[i].y ) * scale;
        }
    }    break;
    };
}


void surf_billboard::render(surf_context_ptr ctx, const surf_vector3 &pos) const
{
    if (!m_image) return;
#ifndef SQC_OBJECT_DISABLE_DRAWING
    
    surf_vector3 positions[4];
    const surf_viewport* view_port = ctx->get_viewport();
    switch (m_orientation) {
        case billboard_orientation_auto_shadow:
        case billboard_orientation_static_up:
            positions[0] = pos+surf_vector3(m_corners[0].x,m_corners[0].y,0);
            positions[1] = pos+surf_vector3(m_corners[1].x,m_corners[1].y,0);
            positions[2] = pos+surf_vector3(m_corners[2].x,m_corners[2].y,0);
            positions[3] = pos+surf_vector3(m_corners[3].x,m_corners[3].y,0);
            break;
            
        case billboard_orientation_to_camera:
        {
            surf_vector3 dir_to_cam = view_port->cam_pos - pos;
            dir_to_cam = dir_to_cam.normalize();
            
            surf_vector3 right = surf_vector3::cross(view_port->camY, dir_to_cam);
            surf_vector3 up = surf_vector3::cross(dir_to_cam, right);
            
            positions[0] = pos + right * m_corners[0].x + up * m_corners[0].y;
            positions[1] = pos + right * m_corners[1].x + up * m_corners[1].y;
            positions[2] = pos + right * m_corners[2].x + up * m_corners[2].y;
            positions[3] = pos + right * m_corners[3].x + up * m_corners[3].y;
        }
        case billboard_orientation_screen:
        {
            positions[0] = pos + view_port->camX * m_corners[0].x + view_port->camY * m_corners[0].y;
            positions[1] = pos + view_port->camX * m_corners[1].x + view_port->camY * m_corners[1].y;
            positions[2] = pos + view_port->camX * m_corners[2].x + view_port->camY * m_corners[2].y;
            positions[3] = pos + view_port->camX * m_corners[3].x + view_port->camY * m_corners[3].y;
        }
            break;
        case billboard_orientation_rotate_z:
            positions[0] = pos + view_port->camX * m_corners[0].x;
            positions[1] = pos + view_port->camX * m_corners[1].x;
            positions[2] = pos + view_port->camX * m_corners[2].x;
            positions[3] = pos + view_port->camX * m_corners[3].x;
            positions[0].z += m_corners[0].y;
            positions[1].z += m_corners[1].y;
            positions[2].z += m_corners[2].y;
            positions[3].z += m_corners[3].y;
            break;
        default:
            //sstl_assert(false);
            break;
    };
    do_render(ctx,pos,&positions[0],&m_tex_coords[0]);
#endif
}

void surf_billboard::render(surf_context_ptr ctx, const surf_vector3 &pos, const surf::surf_val angle, surf::surf_val scale ) const
{
    if (!m_image) return;
#ifndef SQC_OBJECT_DISABLE_DRAWING
    
    surf_vector3 positions[4];
    const surf_viewport* view_port = ctx->get_viewport();
    
    points_rotated(positions, view_port, pos, angle,scale);
    
    do_render(ctx,pos,&positions[0],&m_tex_coords[0]);
#endif
}


void surf_billboard::render(surf_context_ptr ctx, const surf_vector3& pos, const surf::surf_rect& src_rect, const surf::surf_point& offset, surf_draw_image_flags flags) const {
    if (!m_image) return;
    
#ifndef SQC_OBJECT_DISABLE_DRAWING
    surf_vector3                positions[4];
    surf_vector2                tex_coords[4];
    const surf_viewport* view_port = ctx->get_viewport();
    const bool rotated = flags & draw_image_rotated;
    surf_rect source_rect = src_rect;
    if (rotated) {
        std::swap(source_rect.cx,source_rect.cy);
    }
    calculate_tex_coords(source_rect, tex_coords, rotated);
    surf_vector2 corners[4];
    {
        surf_val w = src_rect.cx;
        surf_val h = src_rect.cy;
        surf_val src_w = (m_corners[surf_image_corner_top_right].x - m_corners[surf_image_corner_top_left].x);
        surf_val src_h = (m_corners[surf_image_corner_top_left].y - m_corners[surf_image_corner_bottom_left].y);
        surf_val dx = src_w / m_image_rect.cx;
        surf_val dy = src_h / m_image_rect.cy;
        surf::surf_point base = m_corners[surf_image_corner_top_left];
        corners[surf_image_corner_top_left] = base + surf_point(offset.x * dx , offset.y * dy);
        corners[surf_image_corner_bottom_left] = base + surf_point(offset.x * dx , -(-offset.y+h) * dy);
        corners[surf_image_corner_top_right] = base + surf_point((offset.x+w) * dx , offset.y * dy);
        corners[surf_image_corner_bottom_right] = base + surf_point((offset.x+w) * dx , -(-offset.y+h) * dy);
    }
    
    switch (m_orientation) {
        case billboard_orientation_auto_shadow:
        case billboard_orientation_static_up:
            positions[0] = pos+surf_vector3(corners[0].x,corners[0].y,0);
            positions[1] = pos+surf_vector3(corners[1].x,corners[1].y,0);
            positions[2] = pos+surf_vector3(corners[2].x,corners[2].y,0);
            positions[3] = pos+surf_vector3(corners[3].x,corners[3].y,0);
            break;
            
        case billboard_orientation_to_camera:
        {
            surf_vector3 dir_to_cam = view_port->cam_pos - pos;
            dir_to_cam = dir_to_cam.normalize();
            
            surf_vector3 right = surf_vector3::cross(view_port->camY, dir_to_cam);
            surf_vector3 up = surf_vector3::cross(dir_to_cam, right);
            
            positions[0] = pos + right * corners[0].x + up * corners[0].y;
            positions[1] = pos + right * corners[1].x + up * corners[1].y;
            positions[2] = pos + right * corners[2].x + up * corners[2].y;
            positions[3] = pos + right * corners[3].x + up * corners[3].y;
        }
            break;
        case billboard_orientation_rotate_z:
            positions[0] = pos + view_port->camX * corners[0].x;
            positions[1] = pos + view_port->camX * corners[1].x;
            positions[2] = pos + view_port->camX * corners[2].x;
            positions[3] = pos + view_port->camX * corners[3].x;
            positions[0].z += corners[0].y;
            positions[1].z += corners[1].y;
            positions[2].z += corners[2].y;
            positions[3].z += corners[3].y;
            break;

        case billboard_orientation_screen: {
        positions[0] = pos + view_port->camX * corners[0].x + view_port->camY * corners[0].y;
        positions[1] = pos + view_port->camX * corners[1].x + view_port->camY * corners[1].y;
        positions[2] = pos + view_port->camX * corners[2].x + view_port->camY * corners[2].y;
        positions[3] = pos + view_port->camX * corners[3].x + view_port->camY * corners[3].y;
        } break;
        default:
            //sstl_assert(false);
            break;
    };
    
    do_render(ctx,pos,&positions[0],&tex_coords[0]);
#endif
}

void surf_billboard::do_render(surf_context_ptr ctx,
                               const surf_vector3& pos,
                               const surf_vector3* positions,
                               const surf_vector2* texcoord) const {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    if (!m_image) return;
    ctx->reset_to_2d();
    m_image->impl->bind();

    m_image->impl->render_ctx->set_blend_type(ctx->get_blend_type() == surf_blend_alpha_additive ? surf_blend_alpha_additive : surf_blend_premultiplied);

    if (ctx->get_brush())
    {
        surf_vector2 brush_tex_coords[4];
        for (int i = 0; i < 4; ++i)
        {
            brush_tex_coords[i].x = m_corners[i].x + pos.x;
            brush_tex_coords[i].y = m_corners[i].y + pos.y;
        }
        m_image->impl->render_ctx->set_brush_mode(&brush_tex_coords[0].x, ctx->get_brush()->impl->get_texture(),
                                                  (surf_dword)surf::surf_brush_mode_mask_inv_alpha);
    } else {
        m_image->impl->render_ctx->set_no_brush();
    }
    
    m_image->impl->render_ctx->draw_quad_3d( texcoord, positions);
#endif
}


END_NAMESPACE_SURF
