#include "surf_ray.h"
#include "surf_math.h"

NAMESPACE_SURF

std::pair<bool, surf_val> surf_ray::intersects(const surf_bounding_sphere& sphere) const
{
    return surf_math::intersects(*this, sphere);
}

std::pair<bool, surf_val> surf_ray::intersects(const surf_aabb& box) const
{
    return surf_math::intersects(*this, box);
}

std::pair<bool, surf_val> surf_ray::intersects(const surf_vector4& plane) const
{
    return surf_math::intersects(*this, plane);
}


std::pair<bool, surf_vector2> surf_ray2d::intersects(std::pair<surf_vector2, surf_vector2> segment) const
{
    // r = ray, s = segment.
    surf_vector2 segment_start = segment.first;
    surf_vector2 segment_end = segment.second;
    surf_vector2 v1 = m_origin - segment_start;
    surf_vector2 v2 = segment_end - segment_start;
    surf_vector2 v3;
    surf_val cross = v1.cross(v2);
    if(cross > 0)
    {
        v3 = m_direction.get_r_perp();
    }
    else
    {
        v3 = m_direction.get_perp();
    }
    float t1 = std::abs(v2.cross(v1)) / v2.dot(v3);
    float t2 = v1.dot(v3) / v2.dot(v3);
    if( t1 > 0 && t2 <= 1 && t2 > 0)
    {
        return std::make_pair(true, surf_vector2(m_origin + m_direction * t1));
    }
    return std::make_pair(false,surf_vector2());
}

std::pair<int, surf_vector2> surf_ray2d::intersects(const surf_rect &box) const
{
    //side 1:left 2:top 3:right 4:bottom
    std::pair<bool, surf_vector2> intersection = intersects(std::make_pair(box.bottom_left(),box.top_left()));
    if(intersection.first)
        return std::make_pair(1,intersection.second);
    intersection = intersects(std::make_pair(box.top_left(),box.top_right()));
    if(intersection.first)
        return std::make_pair(2,intersection.second);
    intersection = intersects(std::make_pair(box.top_right(),box.bottom_right()));
    if(intersection.first)
        return std::make_pair(3,intersection.second);
    intersection = intersects(std::make_pair(box.bottom_left(),box.bottom_right()));
    if(intersection.first)
        return std::make_pair(4,intersection.second);
    return std::make_pair(false,surf_vector2());
}

END_NAMESPACE_SURF
