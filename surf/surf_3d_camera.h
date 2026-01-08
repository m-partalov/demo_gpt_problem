//
//  File.h
//  West3D
//
//  Created by Andrey Kunitsyn on 3/13/13.
//
//

#ifndef __West3D__File__
#define __West3D__File__

#include "surf_defs.h"
#include "surf_vector3.h"
#include "surf_matrix4.h"
#include "surf_aabb.h"
#include "surf_vector4.h"
#include "sqc/sqc_defs.h"

NAMESPACE_SURF

    
class surf_3d_camera {
public:
    surf_vector3    center;
    surf_val        theta;
    surf_val        phi;
    surf_val        radius;
    surf_val        fov;    // radians
    surf_val        near_plane;
    surf_val        far_plane;
    surf_val        zoom;
    
    surf_3d_camera();
    virtual ~surf_3d_camera();
    
    surf_matrix4x4 calc_view_matrix() const;
    surf_matrix4x4 calc_projection_matrix(const surf_nrect& view_rect) const;

    surf_vector3 get_position() const;

    const surf_vector3 get_target() const { return center;}
    void set_target(const surf_vector3& target) { center = target;}
    
private:
    
    
    surf::surf_vector3 spherical_point_to_vector(surf_val theta, surf_val phi, surf_val r) const;
};

struct camera_values
{
    static camera_values make_from(const std::shared_ptr<const surf_3d_camera>& camera)
    {
        camera_values result;
        
        result.position = camera->center;
        result.radius = camera->radius;
        result.phi = camera->phi;
        result.theta = camera->theta;
        
        return result;
    }
    
    surf_vector3 position;
    float radius = 0.0f;
    float phi = 0.0f;
    float theta = 0.0f;
    
    bool operator==(const camera_values& rhs)
    {
        return position == rhs.position && radius == rhs.radius && phi == rhs.phi && theta == rhs.theta;
    }
    
    bool operator!=(const camera_values& rhs)
    {
        return !operator==(rhs);
    }
    
    friend std::ostream& operator<<(std::ostream& stream, const camera_values& values)
    {
        stream << "{ " << values.position << ", R=" << values.radius << ", P=" << values.phi <<", T=" << values.theta << "}";
        return stream;
    }
};

struct surf_viewport
{
    surf_rect rect;
    surf_matrix4x4 view_matrix;
    surf_matrix4x4 projecton;
    surf_matrix4x4 projection_view_matrix;
    surf_matrix4x4 projection_view_matrix_inversed;
    surf_vector3   cam_pos;
    surf_vector3   cam_target;
    surf_bounding_sphere    bounding_sphere;
    
    surf_vector4    frustum_planes[6];

    surf_vector3    camX;
    surf_vector3    camY;
    surf_vector3    camZ;
    surf_vector3    camYnoZ;

    surf_vector2    camXnoZ;

    surf_point    point_to_screen( const surf_vector3& p ) const;
    surf_point    point_to_screen( const surf_vector3& p, const surf_rect& rect ) const;

    surf_vector3 screen_ray_to_xz_plane(const surf_point& spos, surf::surf_val plane_height = 0.0f) const;
    surf_vector3 screen_ray_to_xz_plane(const surf_point& spos, const surf::surf_rect& r, surf::surf_val plane_height = 0.0f) const;
    surf_vector3 screen_ray_to_xy_plane(const surf_point& spos, surf::surf_val plane_height = 0.0f) const;
    surf_vector3 screen_ray_to_xy_plane(const surf_point& spos, const surf::surf_rect& r, surf::surf_val plane_height = 0.0f) const;
    surf_ray        screen_to_ray( const surf_point& spos ) const;
    surf_vector3    unproject( const surf_point& spos, surf_val z) const;
    
    bool point_in_frustum( const surf_vector3& p ) const;
    bool is_intersect_frustum( const surf_bounding_sphere& sphere ) const;
    bool is_intersect_frustum(const surf_ray & ray, surf_val & distance) const;
    enum aabb_intersect_result {
        aabb_full_contain,
        aabb_intersected,
        aabb_full_outdoor
    };
    aabb_intersect_result is_intersect_frustum( const surf_aabb& aabb ) const;
    
    surf_viewport() : view_matrix( surf_matrix4x4::identity ), projecton( surf_matrix4x4::identity ), projection_view_matrix( surf_matrix4x4::identity ) {

    }
    void update_matrix(const surf_3d_camera* camera);
    
    void    update_calculated();

    void    set_region( const surf::surf_rect& rect );

    void make_z_rotated_matrix(surf_matrix4x4& m,const surf::surf_vector3& offset) const;

    inline surf_val get_near_plane() const  { return m_near_plane;}
    inline surf_val get_far_plane() const  { return m_far_plane;}
    inline surf_val get_far_plane_distance() const  { return m_far_plane - m_near_plane;}

private:
    surf_val    m_near_plane;
    surf_val    m_far_plane;
    surf_val    m_fov;
};

END_NAMESPACE_SURF

#define SURF_VIEWPORT_ORTHOGONAL_DEF (surf::surf_viewport*)0


#endif /* defined(__West3D__File__) */
