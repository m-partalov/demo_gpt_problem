//
//  surf_aabb.h
//  West3D
//
//  Created by Andrey Kunitsyn on 3/15/13.
//
//

#ifndef West3D_surf_aabb_h
#define West3D_surf_aabb_h

#include "surf_vector3.h"

NAMESPACE_SURF
#ifdef _WIN32
#undef near
#undef far
#endif

/// bounding sphere
struct surf_bounding_sphere {
    surf_vector3    pos;    ///< center
    surf_val        r;      ///< radius
    surf_bounding_sphere() : r(0.0f) {}
    surf_bounding_sphere(const surf_vector3& pos, surf_val r) : pos(pos),r(r) {}

    const surf_vector3& get_center() const { return pos; }
    surf_val get_radius() const { return r; }

    /// two spheres are intersected
    bool is_intersect( const surf_bounding_sphere& bs ) const {
        surf::surf_vector3 dist = pos - bs.pos;
        return dist.squared_length() < (r+bs.r)*(r+bs.r);
    }

    /// move sphere
    surf_bounding_sphere operator + (const surf_vector3& v) const {
        return surf_bounding_sphere(pos+v,r);
    }

    /// move sphere
    surf_bounding_sphere& operator += (const surf_vector3& v) {
        pos += v;
        return *this;
    }
};

class surf_curve3d;
/// axis-alogned bounding box
struct surf_aabb {

    surf_aabb() {}
    surf_aabb(const surf_vector3& flb, const surf_vector3& nrt) : flb(flb), nrt(nrt) {}

    surf_vector3  flb;    ///< far-left-bottom
    surf_vector3  nrt;    ///< near-right-top
    
    surf_val    top() const { return nrt.z; }
    surf_val    bottom() const { return flb.z; }
    
    surf_val    left() const { return flb.y; }
    surf_val    right() const { return nrt.y; }

    surf_val    near() const { return nrt.x; }
    surf_val    far() const { return flb.x; }

    const surf_vector3  near_left_bottom() const { return surf_vector3(near(),left(),bottom()); }
    const surf_vector3& far_left_bottom() const { return flb; }
    const surf_vector3  near_left_top() const { return surf_vector3(near(),left(),top()); }
    const surf_vector3  far_left_top() const { return surf_vector3(far(),left(),top()); }
    const surf_vector3  near_right_bottom() const { return surf_vector3(near(),right(),bottom()); }
    const surf_vector3  far_right_bottom() const { return surf_vector3(far(),right(),bottom()); }
    const surf_vector3& near_right_top() const { return nrt; }
    const surf_vector3  far_right_top() const { return surf_vector3(far(),right(),top()); }
    
    /// extend bounding-box for include point
    void extend( const surf_vector3& p ) {
        if (p.y<left()) flb.y = p.y;
        else if (p.y>right()) nrt.y = p.y;
        if (p.z<bottom()) flb.z = p.z;
        else if (p.z>top()) nrt.z = p.z;
        if (p.x>near()) nrt.x = p.x;
        else if (p.x<far()) flb.x = p.x;
    }
    /// extend bounding-box for include other aabb
    void extend( const surf_aabb& aabb ) {
        extend(aabb.flb);
        extend(aabb.nrt);
    }
    
    /// check point inside bb
    bool is_inside( const surf_vector3& p ) const {
        return
        p.x >= flb.x && p.x <= nrt.x &&
        p.y >= flb.y && p.y <= nrt.y &&
        p.z >= flb.z && p.z <= nrt.z;
    }
    
    surf_val size_x() const { return nrt.x - flb.x ; }
    surf_val size_y() const { return nrt.y - flb.y ; }
    surf_val size_z() const { return nrt.z - flb.z ; }

    surf_aabb & operator=(const surf_aabb& o)
    {
        flb = o.flb;
        nrt = o.nrt;
        
        return *this;
    }

    void draw(surf_context_ptr ctx, const surf_matrix4x4& tr) const ;
    void draw(surf::surf_curve3d& curve, const surf_matrix4x4& tr) const ;
    void draw_transformed(surf_curve3d& c, const surf_matrix4x4& tr) const ;
    void draw(surf_context_ptr ctx, const surf_vector3 &pos, const surf_vector2& dir) const ;

    surf_vector3 center() const  { return (flb + nrt) * 0.5f; }
    
    surf_bounding_sphere get_sphere() const {
        surf_vector3 pos = center();
        return surf_bounding_sphere(pos,(flb-pos).length());
    }
    
    surf_aabb& operator += ( const surf_vector3& v ) {
        flb += v;
        nrt += v;
        return *this;
    }

    surf_aabb transform(const surf_matrix4x4& tr ) const;
    surf_aabb transform_aligned(const surf_matrix4x4& tr ) const;

    bool is_empty() const {
        return flb.x == 0 && flb.y == 0 && flb.z == 0 && nrt.x == 0 && nrt.y == 0 && nrt.z == 0;
    }
};

inline std::ostream &operator << ( std::ostream &o, surf_aabb const &p ) {
    return o << "{" << p.flb << ", " << p.nrt << "}";
}

END_NAMESPACE_SURF

SSTL_DECLARE_PRIMITIVE_TYPE(surf::surf_aabb)

#endif
