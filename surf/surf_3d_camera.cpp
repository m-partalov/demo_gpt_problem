//
//  File.cpp
//  West3D
//
//  Created by Andrey Kunitsyn on 3/13/13.
//
//

#include "surf_matrix4.h"
#include "surf_3d_camera.h"
#include "surf_math.h"

#include <limits>

NAMESPACE_SURF

surf_3d_camera::surf_3d_camera()
    :theta(M_PI/4)
    ,phi(0)
    ,radius(20.0f)
    ,fov(0.4f)
    ,near_plane(1.0f)
    ,far_plane(1200.0f)
{}

surf_3d_camera::~surf_3d_camera()
{}

surf_matrix4x4 surf_3d_camera::calc_view_matrix() const {
    surf_matrix4x4 res = surf_matrix4x4::identity;
    surf_vector3 cam_pos = get_position();
    surf::surf_vector3 up = spherical_point_to_vector(theta-M_PI/2,phi,1.0f);
    res = surf_matrix4x4::look_at(cam_pos, center, up);
    return res;
}

surf::surf_vector3 surf_3d_camera::spherical_point_to_vector(surf_val theta, surf_val phi, surf_val r) const
{
    return surf::surf_vector3(r * sinf(theta) * sinf(phi),
                              -r * sinf(theta) * cosf(phi),
                              r * cosf(theta));
}

surf_vector3 surf_3d_camera::get_position() const
{
    return center + spherical_point_to_vector(theta, phi, radius);
}

surf_matrix4x4  surf_3d_camera::calc_projection_matrix(const surf_nrect& view_rect) const
{
    const surf::surf_nsize &ssize = view_rect.size();
    return surf::surf_matrix4x4::perspective(fov/M_PI*180.0f,(float)ssize.cx/(float)ssize.cy,near_plane,far_plane);
}


static surf_vector3 vec_z(0,0,1);
static surf_vector3 vec_y(0,1,0);
static surf_vector3 vec_0(0,0,0);

void surf_viewport::update_matrix(const surf_3d_camera* camera)
{
    view_matrix = camera->calc_view_matrix();
    projecton = camera->calc_projection_matrix(rect);
    cam_pos = camera->get_position();
    cam_target = camera->get_target();

    m_near_plane = camera->near_plane;
    m_far_plane = camera->far_plane;
    m_fov = camera->fov;

    surf_val view_len = camera->far_plane - camera->near_plane;
    surf_val height = view_len * tanf(camera->fov * 0.5f);
    surf_val width = height * rect.cx / rect.cy; /// todo : use aspect ?
    surf_vector3 P(0.0f, camera->near_plane + view_len * 0.5f , 0);
    surf_vector3 Q(width,view_len,height);
    surf_vector3 diff = P - Q;

    surf_vector3 cam_look = cam_target - cam_pos;
    cam_look.normalize();

    bounding_sphere.r = diff.length();
    bounding_sphere.pos = cam_pos + cam_look * (camera->near_plane + view_len*0.5f);

    update_calculated();
}

void surf_viewport::update_calculated() {
    
    projection_view_matrix = projecton * view_matrix;
    projection_view_matrix_inversed = projection_view_matrix.inverted();
    
    /// update bounding sphere

    
    surf::surf_matrix4x4 view_matrix_inverted = view_matrix.inverted();
    

    camZ = view_matrix_inverted.transform_point(vec_z) - view_matrix_inverted.transform_point(vec_0);
    camZ.normalize();
    camY = view_matrix_inverted.transform_point(vec_y) - view_matrix_inverted.transform_point(vec_0);
    camY.normalize();
    camX = surf_vector3::cross(camY,camZ);
    camX.normalize();
    camYnoZ = surf_vector3::cross(camX,vec_z);
    

    camXnoZ = camX.xy();
    camXnoZ.normalize();
    
    /// update bounding planes
    /// code from http://pmg.org.ru/nehe/nehex2.htm
    
    /* right plane */
    frustum_planes[0].x = projection_view_matrix.matrix[ 3] - projection_view_matrix.matrix[ 0];
    frustum_planes[0].y = projection_view_matrix.matrix[ 7] - projection_view_matrix.matrix[ 4];
    frustum_planes[0].z = projection_view_matrix.matrix[11] - projection_view_matrix.matrix[ 8];
    frustum_planes[0].w = projection_view_matrix.matrix[15] - projection_view_matrix.matrix[12];
    
    /* normalize */
    frustum_planes[0] *= 1.0f / frustum_planes[0].length3();
    
    /* left plane */
    frustum_planes[1].x = projection_view_matrix.matrix[ 3] + projection_view_matrix.matrix[ 0];
    frustum_planes[1].y = projection_view_matrix.matrix[ 7] + projection_view_matrix.matrix[ 4];
    frustum_planes[1].z = projection_view_matrix.matrix[11] + projection_view_matrix.matrix[ 8];
    frustum_planes[1].w = projection_view_matrix.matrix[15] + projection_view_matrix.matrix[12];
    
    /* normalize */
    frustum_planes[1] *= 1.0f / frustum_planes[1].length3();
    
    /* bottom plane */
    frustum_planes[2].x = projection_view_matrix.matrix[ 3] + projection_view_matrix.matrix[ 1];
    frustum_planes[2].y = projection_view_matrix.matrix[ 7] + projection_view_matrix.matrix[ 5];
    frustum_planes[2].z = projection_view_matrix.matrix[11] + projection_view_matrix.matrix[ 9];
    frustum_planes[2].w = projection_view_matrix.matrix[15] + projection_view_matrix.matrix[13];
    
    /* normalize */
    frustum_planes[2] *= 1.0f / frustum_planes[2].length3();
    
    /* top plane */
    frustum_planes[3].x = projection_view_matrix.matrix[ 3] - projection_view_matrix.matrix[ 1];
    frustum_planes[3].y = projection_view_matrix.matrix[ 7] - projection_view_matrix.matrix[ 5];
    frustum_planes[3].z = projection_view_matrix.matrix[11] - projection_view_matrix.matrix[ 9];
    frustum_planes[3].w = projection_view_matrix.matrix[15] - projection_view_matrix.matrix[13];
    
    /* normalize*/
    frustum_planes[3] *= 1.0f / frustum_planes[3].length3();
    
    /* far plane */
    frustum_planes[4].x = projection_view_matrix.matrix[ 3] - projection_view_matrix.matrix[ 2];
    frustum_planes[4].y = projection_view_matrix.matrix[ 7] - projection_view_matrix.matrix[ 6];
    frustum_planes[4].z = projection_view_matrix.matrix[11] - projection_view_matrix.matrix[10];
    frustum_planes[4].w = projection_view_matrix.matrix[15] - projection_view_matrix.matrix[14];
    
    /* normalize */
    frustum_planes[4] *= 1.0f / frustum_planes[4].length3();
    
    /* near plane */
    frustum_planes[5].x = projection_view_matrix.matrix[ 3] + projection_view_matrix.matrix[ 2];
    frustum_planes[5].y = projection_view_matrix.matrix[ 7] + projection_view_matrix.matrix[ 6];
    frustum_planes[5].z = projection_view_matrix.matrix[11] + projection_view_matrix.matrix[10];
    frustum_planes[5].w = projection_view_matrix.matrix[15] + projection_view_matrix.matrix[14];
    
    /* normalize */
    frustum_planes[5] *= 1.0f / frustum_planes[5].length3();
}

void surf_viewport::set_region(const surf_rect &rect)
{
    ///const surf::surf_nsize &ssize = view_rect.size();
    //return surf::surf_matrix4x4::perspective(fov/M_PI*180.0f,(float)ssize.cx/(float)ssize.cy,near_plane,far_plane);

    surf_val near_height = 2.0f * tanf( m_fov / 2.0f ) * m_near_plane;
    surf_val near_width = near_height * (this->rect.cx) / (this->rect.cy);

    surf_val right = 0.5f * near_width;
    surf_val top = 0.5f * near_height;
    surf_val left = -0.5f * near_width;
    surf_val bottom = -0.5f * near_height;

    surf_val l_x = rect.left() / this->rect.cx;
    surf_val r_x = rect.right() / this->rect.cx;

    surf_val b_y = rect.bottom() / this->rect.cy;
    surf_val t_y = rect.top() / this->rect.cy;

    surf_val new_left = left * (1.0f-l_x) + right * l_x;
    surf_val new_right = left * (1.0f-r_x) + right * r_x;

    surf_val new_bottom = bottom * (1.0f-b_y) + top * b_y;
    surf_val new_top = bottom * (1.0f-t_y) + top * t_y;

    projecton = surf::surf_matrix4x4::frustum(new_left,new_right,new_bottom,new_top,m_near_plane,m_far_plane);
    this->rect = rect;
    this->rect.x = 0;
    this->rect.y = 0;

    update_calculated();
}

bool surf_viewport::point_in_frustum( const surf_vector3& pt ) const {
    for( int p = 0; p < 6; p++ )
        if( frustum_planes[p].x * pt.x + frustum_planes[p].y * pt.y + frustum_planes[p].z * pt.z + frustum_planes[p].w <= 0 )
            return false;
    return true;
}

bool surf_viewport::is_intersect_frustum( const surf_bounding_sphere& sphere ) const {
    for( int p = 0; p < 6; p++ )
    {
        float d = frustum_planes[p].x * sphere.pos.x + frustum_planes[p].y * sphere.pos.y + frustum_planes[p].z * sphere.pos.z + frustum_planes[p].w;
        if( d <= -sphere.r )
            return false;
    }
    return true;
}

bool surf_viewport::is_intersect_frustum(const surf_ray & ray, surf_val & distance) const {
    
    const surf_val ZERO = 0.0f;
    const surf_val MAX  = std::numeric_limits<surf_val>::max();
    
    surf_val result = MAX;
    std::pair<bool, surf_val> intersect_result;
    for(int p = 0; p < 6; ++p)
    {
        intersect_result = ray.intersects(frustum_planes[p]);
        
        // if the ray's origin is in the negative half-space of one of the frustum's planes
        // and it does not intersect that same plane, then it does not intersect the frustum
        const surf_vector3 normal(frustum_planes[p].x, frustum_planes[p].y, frustum_planes[p].z);
        const surf_val hs = normal.dot(ray.get_origin()) + frustum_planes[p].w;
        if(hs < ZERO && !intersect_result.first)
            return false;
        
        // otherwise, the intersection distance is the minimum planes's intersection distance
        if(intersect_result.first)
            result = std::min(result, intersect_result.second);
        
    }
    
    distance = result;
    return true;
}

static inline bool point_in_plane(const surf_vector4& p, surf_val x, surf_val y, surf_val z)
{
    return (p.x * x + p.y * y + p.z * z + p.w) > 0;
}

static inline bool point_in_plane(const surf_vector4& p, const surf_vector3& pt)
{
    return point_in_plane(p, pt.x, pt.y, pt.z);
}

surf_viewport::aabb_intersect_result surf_viewport::is_intersect_frustum( const surf_aabb& aabb ) const {

    int plane_counter = 0;
    for( int p = 0; p < 6; ++p )
    {
        const surf_vector4& plane = frustum_planes[p];
        int counter = 0;
        if (point_in_plane(plane, aabb.nrt.x, aabb.flb.y, aabb.flb.z))
            ++counter;
        if (point_in_plane(plane, aabb.nrt.x, aabb.nrt.y, aabb.flb.z))
            ++counter;
        if (point_in_plane(plane, aabb.nrt.x, aabb.flb.y, aabb.nrt.z))
            ++counter;
        if (point_in_plane(plane, aabb.nrt.x, aabb.nrt.y, aabb.nrt.z))
            ++counter;
        if (point_in_plane(plane, aabb.flb.x, aabb.flb.y, aabb.flb.z))
            ++counter;
        if (point_in_plane(plane, aabb.flb.x, aabb.nrt.y, aabb.flb.z))
            ++counter;
        if (point_in_plane(plane, aabb.flb.x, aabb.flb.y, aabb.nrt.z))
            ++counter;
        if (point_in_plane(plane, aabb.flb.x, aabb.nrt.y, aabb.nrt.z))
            ++counter;
        if(counter == 0)
            return aabb_full_outdoor;
        if(counter == 8)
        {
            plane_counter++;
        }
        
    }
    if (plane_counter < 6)
        return aabb_intersected;
    return aabb_full_contain;
}

surf_point    surf_viewport::point_to_screen(const surf_vector3 &p) const {
//    surf_matrix4x4 vp = projecton * view_matrix;
    surf_vector3 ssp = FAST_Matrix4TransformVector3(projection_view_matrix.matrix, p);
    const surf::surf_size &ssize = rect.size();
    return surf_point( (0.5+ssp.x*0.5)*ssize.cx, (0.5+ssp.y*0.5) * ssize.cy );
}

surf_point    surf_viewport::point_to_screen( const surf_vector3& p, const surf_rect& rect ) const {
    surf_vector3 ssp = FAST_Matrix4TransformVector3(projection_view_matrix.matrix, p);
    return surf_point( rect.x+(0.5+ssp.x*0.5)*rect.cx, rect.y + (0.5+ssp.y*0.5) * rect.cy );
}


static surf_vector3 unprojectx( const surf::surf_matrix4x4& m, const surf::surf_point& p, float z) {
    surf_vector4 wpos(p.x,p.y,z,1.0f);
    wpos = m * wpos;
    wpos.x /= wpos.w;
    wpos.y /= wpos.w;
    wpos.z /= wpos.w;
    return surf_vector3(wpos.x,wpos.y,wpos.z);
}

surf_vector3    surf_viewport::unproject( const surf_point& spos, surf_val z) const {
    const surf::surf_size &ssize = rect.size();
    surf_point sspos = surf_point(  (spos.x / ssize.cx)*2 - 1, (spos.y / ssize.cy)*2 - 1 );
    const surf_matrix4x4& vpi = projection_view_matrix_inversed;
    return unprojectx(vpi, sspos, z);
}

surf_vector3 surf_viewport::screen_ray_to_xz_plane(const surf_point& spos, surf_val height) const {
    return screen_ray_to_xz_plane(spos, rect, height);
}

surf_vector3 surf_viewport::screen_ray_to_xz_plane(const surf_point& spos, const surf::surf_rect& rect, surf_val height) const {
    const surf::surf_nsize &ssize = rect.size();
    surf_point sspos = surf_point((spos.x / ssize.cx) * 2.0f - 1.0f, (spos.y / ssize.cy) * 2.0f - 1.0f);
    const surf_matrix4x4 & vpi = projection_view_matrix_inversed;
    
    surf_vector3 a = unprojectx(vpi, sspos, 0);
    surf_vector3 b = unprojectx(vpi, sspos, 1);
    
    surf::surf_vector3 dir = b - a;
    float k = (height - a.y)/(b.y - a.y);
    return a + dir * k;
}

surf_vector3   surf_viewport::screen_ray_to_xy_plane( const surf_point& spos , surf_val height) const {
    return screen_ray_to_xy_plane(spos,rect,height);
}

surf_vector3    surf_viewport::screen_ray_to_xy_plane(  const surf_point& spos , const surf::surf_rect& rect , surf_val height) const {
    const surf::surf_size ssize = rect.size();
    surf_point sspos = surf_point(  (spos.x / ssize.cx)*2 - 1, (spos.y / ssize.cy)*2 - 1 );
    const surf_matrix4x4& vpi = projection_view_matrix_inversed;
    
    surf_vector3 a = unprojectx(vpi,sspos,0);
    surf_vector3 b = unprojectx(vpi,sspos,1);
    
    surf::surf_vector3 dir = b-a;
    float k = (height - a.z)/(b.z - a.z);
    return a + dir * k;
}

surf_ray surf_viewport::screen_to_ray(const surf_point &spos) const {
    const surf::surf_size ssize = rect.size();
    surf_point sspos = surf_point((spos.x / ssize.cx) * 2 - 1, (spos.y / ssize.cy) * 2 - 1 );
    const surf_matrix4x4& vpi = projection_view_matrix_inversed;
    
    surf_vector3 a = unprojectx(vpi, sspos, 0);
    surf_vector3 b = unprojectx(vpi, sspos, 1);
    
    surf::surf_vector3 dir = b - a;
    return surf_ray(a, dir);
}

 void surf::surf_viewport::make_z_rotated_matrix(surf::surf_matrix4x4 &wMatrix, const surf::surf_vector3 &offset) const
{
    surf::surf_vector3 new_origin = wMatrix.transform_point(offset);
    //float angle = -atan2f(this->camX.x, this->camX.y);
    //float angle = -acosf(vp->camX.y) * (vp->camX.x < 0 ? -1.0 : 1.0);

    /// reconstruct matrix (matrix always affine with translate * rotate * scale )
    /// new translate
    wMatrix.matrix[12] = new_origin.x;
    wMatrix.matrix[13] = new_origin.y;
    wMatrix.matrix[14] = new_origin.z;

    /// extract scale
    surf::surf_val sx = surf_vector3(wMatrix.matrix[0+0*4],wMatrix.matrix[1+0*4],wMatrix.matrix[2+0*4]).length();
    surf::surf_val sy = surf_vector3(wMatrix.matrix[0+1*4],wMatrix.matrix[1+1*4],wMatrix.matrix[2+1*4]).length();
    surf::surf_val sz = surf_vector3(wMatrix.matrix[0+2*4],wMatrix.matrix[1+2*4],wMatrix.matrix[2+2*4]).length();

    float c = camXnoZ.y;   /// cosf(angle);
    float s = -camXnoZ.x;   /// sinf(angle);
    
    /* rotate only around z-axis */
    wMatrix.matrix[0+0*4] = c * sx;
    wMatrix.matrix[1+0*4] = s * sx;
    wMatrix.matrix[2+0*4] = 0.0f;
    
    wMatrix.matrix[0+1*4] = -s * sy;
    wMatrix.matrix[1+1*4] = c * sy;
    wMatrix.matrix[2+1*4] = 0.0f;
    
    wMatrix.matrix[0+2*4] = 0.0f;
    wMatrix.matrix[1+2*4] = 0.0f;
    wMatrix.matrix[2+2*4] = sz;
    
    
   
    /// already scaled
//    wMatrix.matrix[3+4*0] *= sx;
//    wMatrix.matrix[3+4*1] *= sy;
//    wMatrix.matrix[3+4*2] *= sz;

    //wMatrix = wMatrix * surf::surf_matrix4x4::rotate_z(angle);  /// todo: inline it
}

END_NAMESPACE_SURF
