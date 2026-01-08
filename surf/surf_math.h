//
//  surf_math.h
//  West3D
//
//  Created by Andrey Kunitsyn on 5/31/13.
//
//

#ifndef __West3D__surf_math__
#define __West3D__surf_math__

#include <map>
#include <algorithm>
#include <limits>

#include "surf_defs.h"
#include "surf_vector3.h"
#include "surf_vector4.h"
#include "surf_ray.h"
#include "surf_aabb.h"

NAMESPACE_SURF

extern void (*FAST_Matrix4Mul)(const float* b, const float* a, float* output);
extern void (*FAST_Matrix4MulVector4)(const float* m, const float* v, float* output);
extern surf_vector3 (*FAST_Matrix4TransformVector3)(const float* m, const surf_vector3& v);

struct BuildContext {
       BuildContext();
       BuildContext(surf_image_points* out_buffer,surf_color acolor);

       surf_image_points buffer;
       surf_image_points* buffer_out;
       surf_color color;
       size_t ibase;
       void add_vertex(const surf_point& p,const surf_point& tp);
       void add_vertex(const surf_point& p,float tx,float ty);
       void add_triangle(size_t i1,size_t i2,size_t i3);
};
struct BuildLineContext : BuildContext {
       float W;
       float tx;
       float ty;
       float th;
};

void initialize_neon();

bool generate_line_mesh(const std::vector<surf_point>& points, surf_image_points& mesh, const surf_image_ptr &img, const surf::surf_val& custom_width = -1.0f);

///////////////////////////////////////////////////////////////////////////////

class surf_math
{
public:
    /** Ray / sphere intersection, returns boolean result and distance. */
    static std::pair<bool, surf_val> intersects(const surf_ray& ray, const surf_bounding_sphere& sphere, bool discard_inside = true);

    /** Ray / box intersection, returns boolean result and distance. */
    static std::pair<bool, surf_val> intersects(const surf_ray& ray, const surf_aabb& box);
    
    /** Ray / triangle intersection, returns boolean result and distance. */
    static std::pair<bool, surf_val> intersects(const surf_ray& ray, const surf_vector3& v0, const surf_vector3& v1, const surf_vector3& v2);
    /** Ray / plane intersection, returns boolean result and distance. */
    static std::pair<bool, surf_val> intersects(const surf_ray& ray, const surf_vector4& plane);

    static bool polygon_intersection_test(std::vector<surf_point>& polygon_a, std::vector<surf_point>& polygon_b);
};

NAMESPACE_MATH_CORE

const surf::surf_val EPSILON = std::numeric_limits<surf_val>::epsilon();
const surf::surf_val ZERO = 0.0f;

/* linearly interpolate between two values */
template<typename _Type>
inline _Type mix(const _Type & x, const _Type & y, surf::surf_val a)
{
	return x * (1.0f - a) + y * a;
}

/* constrain a value to lie between two further values */
template<typename _Type>
inline _Type clamp(const _Type & v, const _Type & min_v, const _Type & max_v)
{
	return std::min(std::max(v, min_v), max_v);
}

/* Hermite interpolation between two values */
inline surf::surf_val smoothstep(surf::surf_val edge0, surf::surf_val edge1, surf::surf_val v)
{
	surf::surf_val t;
	t = clamp((v - edge0) / (edge1 - edge0), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}
	
END_NAMESPACE_MATH_CORE
	
END_NAMESPACE_SURF

#endif /* defined(__West3D__surf_math__) */
