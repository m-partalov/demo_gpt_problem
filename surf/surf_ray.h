#ifndef SURF_RAY_H
#define SURF_RAY_H

#include <map>
#include "surf_defs.h"
#include "surf_vector3.h"
#include "surf_vector4.h"

NAMESPACE_SURF

/** Representation of a ray in space, i.e. a line with an origin and direction. */
class surf_ray
{
private:
    surf_vector3 m_origin;
    surf_vector3 m_direction;

public:
    surf_ray() {}
    surf_ray(const surf_vector3& origin, const surf_vector3& direction) : m_origin(origin), m_direction(direction) {}

    /** Sets the origin of the ray. */
    void set_origin(const surf_vector3& origin) {m_origin = origin;}
    /** Gets the origin of the ray. */
    const surf_vector3& get_origin(void) const {return m_origin;}

    /** Sets the direction of the ray. */
    void set_direction(const surf_vector3& dir) {m_direction = dir;}
    /** Gets the direction of the ray. */
    const surf_vector3& get_direction(void) const {return m_direction;}

    /** Gets the position of a point t units along the ray. */
    surf_vector3 get_point(surf_val t) const {
        return surf_vector3(m_origin + (m_direction * t));
    }

    /** Gets the position of a point t units along the ray. */
    surf_vector3 operator*(surf_val t) const {
        return get_point(t);
    }

    /** Tests whether this ray intersects the given sphere.
     @return A pair structure where the first element indicates whether
     an intersection occurs, and if true, the second element will
     indicate the distance along the ray at which it intersects.
     This can be converted to a point in space by calling getPoint().
     */
    std::pair<bool, surf_val> intersects(const surf_bounding_sphere& sphere) const;

    /** Tests whether this ray intersects the given box.
     @return A pair structure where the first element indicates whether
     an intersection occurs, and if true, the second element will
     indicate the distance along the ray at which it intersects.
     This can be converted to a point in space by calling get_point().
     */
    std::pair<bool, surf_val> intersects(const surf_aabb& box) const;
    
    /** Tests whether this ray intersects the given plane
     @return A pair structure where the first element indicates whether
     an intersection occurs, and if true, the second element will
     indicate the distance along the ray at which it intersects.
     This can be converted to a point in space by calling get_point().
     */
    std::pair<bool, surf_val> intersects(const surf_vector4& plane) const;
};

class surf_ray2d
{
private:
    surf_vector2 m_origin;
    surf_vector2 m_direction;

public:
    surf_ray2d() {}
    surf_ray2d(const surf_vector2& origin, const surf_vector2& direction) : m_origin(origin), m_direction(direction) {}

    /** Sets the origin of the ray. */
    void set_origin(const surf_vector2& origin) {m_origin = origin;}
    /** Gets the origin of the ray. */
    const surf_vector2& get_origin(void) const {return m_origin;}

    /** Sets the direction of the ray. */
    void set_direction(const surf_vector2& dir) {m_direction = dir;}
    /** Gets the direction of the ray. */
    const surf_vector2& get_direction(void) const {return m_direction;}

    /** Gets the position of a point t units along the ray. */
    surf_vector2 get_point(surf_val t) const {
        return surf_vector2(m_origin + (m_direction * t));
    }

    /** Gets the position of a point t units along the ray. */
    surf_vector2 operator*(surf_val t) const {
        return get_point(t);
    }
    std::pair<bool, surf_vector2> intersects(std::pair<surf::surf_vector2,surf::surf_vector2> a_segment) const;
    /** Tests whether this ray intersects the given box.
     @return A pair structure where the first element indicate intersection side 1:left 2:top 3:right 4:bottom, 0 - no intersections
     */
    std::pair<int, surf_vector2> intersects(const surf_rect& box) const;
};
END_NAMESPACE_SURF

#endif // SURF_RAY_H
