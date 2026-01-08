//
//  surf_math.cpp
//  West3D
//
//  Created by Andrey Kunitsyn on 5/31/13.
//
//

#include "surf_math.h"
#include "surf_matrix4.h"
#include "surf_vector3.h"
#include "surf_ray.h"
#include "surf_aabb.h"
#include "surf_gl.h"

#include <limits>

#if defined( __arm__ )
#if defined( __ANDROID__ )
#include "cpu-features.h"

extern "C" uint64_t    android_getCpuFeatures(void);

//#define SURF_USE_NEON
#ifdef SURF_USE_NEON

NAMESPACE_SURF
bool surf_math_used_neon() {
    return android_getCpuFeatures() & ANDROID_CPU_ARM_FEATURE_NEON;
}
END_NAMESPACE_SURF
#endif //#ifdef SURF_USE_NEON
#else //#if defined( __ANDROID__ )

#include <arm/arch.h>
#if defined( _ARM_ARCH_7 )

#define SURF_USE_NEON
#define SURF_USE_NEON_ALWAYS
NAMESPACE_SURF
bool surf_math_used_neon() {
    return true;
}
END_NAMESPACE_SURF
#endif //#if defined( _ARM_ARCH_7 )
#endif //#if defined( __ANDROID__ )
#endif //#if defined( __arm__ )

#ifndef SURF_USE_NEON
NAMESPACE_SURF
bool surf_math_used_neon() {

    return false;
}
END_NAMESPACE_SURF
#endif

NAMESPACE_SURF

static const float null_matrix4[] = {
    0.0f,0.0f,0.0f,0.0f,
    0.0f,0.0f,0.0f,0.0f,
    0.0f,0.0f,0.0f,0.0f,
    0.0f,0.0f,0.0f,0.0f
};

static const float identity_matrix4[] = {
    1.0f,0.0f,0.0f,0.0f,
    0.0f,1.0f,0.0f,0.0f,
    0.0f,0.0f,1.0f,0.0f,
    0.0f,0.0f,0.0f,1.0f
};

const surf_matrix4x4 surf_matrix4x4::null = surf_matrix4x4(null_matrix4);
const surf_matrix4x4 surf_matrix4x4::identity = surf_matrix4x4(identity_matrix4);


surf_matrix4x4::surf_matrix4x4(const float *init_matrix, surf_matrix_3x4_construct_tag)
{
    for (int i=0; i<3; i++) {
        for (int j=0;j<4;++j) {
            matrix[i+j*4] = (float) init_matrix[i*4+j];
        }
    }

    matrix[3]=0.0f;
    matrix[7]=0.0f;
    matrix[11]=0.0f;
    matrix[15]=1.0f;
}

BuildContext::BuildContext():ibase(0){}
BuildContext::BuildContext(surf_image_points* out_buffer,surf_color acolor):buffer_out(out_buffer),color(acolor),ibase(0){}

void BuildContext::add_vertex(const surf_point& p,const surf_point& tp) {
           size_t pos = buffer.size();
           buffer.resize(pos+1);
           surf_image_point* vertex = &buffer[pos];
           vertex->color = color;
           vertex->dst = p;
           vertex->src.x = tp.x;
           vertex->src.y = tp.y;
}
void BuildContext::add_vertex(const surf_point& p,float tx,float ty) {
           size_t pos = buffer.size();
           buffer.resize(pos+1);
           surf_image_point* vertex = &buffer[pos];
           vertex->color = color;
           vertex->dst = p;
           vertex->src.x = tx;
           vertex->src.y = ty;
}
void BuildContext::add_triangle(size_t i1,size_t i2,size_t i3) {
           sstl_assert(ibase+i1<buffer.size());
           sstl_assert(ibase+i2<buffer.size());
           sstl_assert(ibase+i3<buffer.size());
           buffer_out->push_back(buffer[ibase+i1]);
           buffer_out->push_back(buffer[ibase+i2]);
           buffer_out->push_back(buffer[ibase+i3]);
}


   static inline surf::surf_point normal(const surf::surf_point& p) {
       return surf::surf_point(-p.y,p.x);
   }

   static const size_t corner_vertexes = 2;
   static const size_t corner_indexes = 0;


   static float build_corner( const surf_point& p,
                            const surf_point& dir_l,
                            const surf_point& dir_r,
                            BuildLineContext* buffer,
                              surf_point& out_top,
                              surf_point& out_bottom) {
       float median_len = buffer->W / std::sqrt( ( 1.0f - (-dir_l).dot(dir_r) ) / 2.0f );
       surf_point median_dir = (dir_r-dir_l).normalized();
       surf_point median = median_dir * median_len;
       float offset = median.dot(-dir_l);

       if (offset > buffer->W * 2) {
           median = median_dir * buffer->W;
       }


       surf_point inner_pnt = p + median;
       surf_point outer_pnt = p - median_dir * buffer->W;



       float cw = (normal(dir_r).dot(-dir_l) > 0 ? 1.0f : -1.0f);


       if (cw < 0) {

           out_top = outer_pnt;
           out_bottom = inner_pnt;

       } else {

           out_top = inner_pnt;
           out_bottom = outer_pnt;

       }

       return offset;
   }


   static surf_point get_dir_next(const std::vector<surf_point>& points,size_t i)  {
       const size_t size = points.size();
       if (i<=(size-2)) {
           return (points[i+1]-points[i]).normalized();
       }
       return (points.front()-points.back()).normalized();
   }



bool generate_line_mesh(const std::vector<surf_point>& points_, surf_image_points& mesh , const surf_image_ptr &img, const surf::surf_val& custom_width) {
#ifndef SQC_OBJECT_DISABLE_DRAWING
    const std::vector<surf_point>& points = points_;
    BuildLineContext ctx;
    ctx.buffer_out = &mesh;
    ctx.color = surf::surf_color(1,1,1,1);
    ctx.ibase = 0;

    float width = custom_width > 0 ? custom_width : img->get_size().cy;
    
    width*=0.5f;
    ctx.W = width;

    float tx = 0;
    float ty = 0;
    float tw = img->get_size().cx;
    float th = img->get_size().cy;

    ctx.tx = img->get_size().cx * 0.5;
    ctx.ty = img->get_size().cy * 0.5;
    ctx.th = img->get_size().cy * 0.5;


    if (points.size()<2)
        return false;

    size_t vtcs = 4 + (points.size()-2)*corner_vertexes;
    size_t indxs = 2 * 3 + (points.size()-2)*(corner_indexes+2*3);
    ctx.buffer.reserve(vtcs);
    mesh.reserve(indxs);
    mesh.clear();

    surf_point dir_l = (points[1]-points[0]).normalized();

    ctx.tx = 0;

    ctx.add_vertex(points[0]+normal(dir_l)*width,ctx.tx,ty);                    // 2
    ctx.add_vertex(points[0]-normal(dir_l)*width,ctx.tx,ty+th);                       // 3

    float length = 0;
    for (size_t i=1;i<points.size();++i) {
        length += (points[i]-points[i-1]).length();
    }
    float tpos = 0;


    std::vector<std::pair<surf::surf_point,surf::surf_point> > middle_points;
    for (size_t i=1;i<(points.size()-1);i++) {
        surf_point dir_r = get_dir_next(points,i);


        surf::surf_point top;
        surf::surf_point bottom;

        build_corner(points[i],dir_l,dir_r,&ctx,top,bottom);

        middle_points.push_back(std::make_pair(top,bottom));



        dir_l = dir_r;
    }
    if (middle_points.size()<3)
        return false;

    const float epsilon = 0.8f;
    /// filter
    for (size_t it=0;it<10;++it) {
        bool end_loop = true;
        for (size_t i=1;i<(middle_points.size()-1);++i) {
            surf::surf_point dir1_l = (middle_points[i].first - middle_points[i-1].first).normalized();
            surf::surf_point dir1_r = (middle_points[i+1].first - middle_points[i].first).normalized();
            if (dir1_l.dot(dir1_r) < epsilon) {
                middle_points[i].first = (middle_points[i-1].first + middle_points[i+1].first)*0.5f;
                middle_points[i+1].first = (middle_points[i+1].first + middle_points[i].first)*0.5f;
                middle_points[i-1].first = (middle_points[i-1].first + middle_points[i].first)*0.5f;
                end_loop = false;
            }
            surf::surf_point dir2_l = (middle_points[i].second - middle_points[i-1].second).normalized();
            surf::surf_point dir2_r = (middle_points[i+1].second - middle_points[i].second).normalized();
            if (dir2_l.dot(dir2_r) < epsilon) {
                middle_points[i].second = (middle_points[i-1].second + middle_points[i+1].second)*0.5f;
                middle_points[i+1].second = (middle_points[i+1].second + middle_points[i].second)*0.5f;
                middle_points[i-1].second = (middle_points[i-1].second + middle_points[i].second)*0.5f;
                end_loop = false;
            }
        }
        if (end_loop)
            break;
    }
    for (size_t i=0;i<middle_points.size();++i) {
        tpos += (points[i+1]-points[i]).length();

        ctx.tx = (tpos / length) * tw;

        ctx.add_vertex(middle_points[i].first,ctx.tx,ty);
        ctx.add_vertex(middle_points[i].second,ctx.tx,ty+th);
        ctx.add_triangle(0,1,3);
        ctx.add_triangle(0,3,2);
        ctx.ibase+=2;
    }

    //dir_l = get_dir_next(points,points.size()-1);

    //ctx.add_vertex(points[0]+dir_l.normal()*width,tx+tw*0.5f,ty+th);
    //ctx.add_vertex(points[0]-dir_l.normal()*width,tx+tw*0.5f,ty);

    ctx.tx = tw;
    ctx.add_vertex(points.back()+normal(dir_l)*width,ctx.tx,ty);
    ctx.add_vertex(points.back()-normal(dir_l)*width,ctx.tx,ty+th);

    /// last segment
    ctx.add_triangle(0,1,3);
    ctx.add_triangle(0,3,2);
    ctx.ibase+=2;

    sstl_assert(ctx.buffer.size()==vtcs);
    sstl_assert(mesh.size()==indxs);
#endif
    return true;
}


void FAST_Matrix4Mul_C(const float* a, const float* b, float* output) {
    
    for (int x=0; x<4; x++)
    {
        for (int y=0; y<4; y++)
        {
            output[x+y*4] =
            a[0*4 + x]*b[y*4 + 0] +
            a[1*4 + x]*b[y*4 + 1] +
            a[2*4 + x]*b[y*4 + 2] +
            a[3*4 + x]*b[y*4 + 3];
        }
    }
    
}



void FAST_Matrix4MulVector4_C(const float* m, const float* v, float* output) {
    output[0] = m[0*4+0]*v[0] + m[1*4+0]*v[1] + m[2*4+0]*v[2] + m[3*4+0]*v[3];
    output[1] = m[0*4+1]*v[0] + m[1*4+1]*v[1] + m[2*4+1]*v[2] + m[3*4+1]*v[3];
    output[2] = m[0*4+2]*v[0] + m[1*4+2]*v[1] + m[2*4+2]*v[2] + m[3*4+2]*v[3];
    output[3] = m[0*4+3]*v[0] + m[1*4+3]*v[1] + m[2*4+3]*v[2] + m[3*4+3]*v[3];
}

surf_vector3 FAST_Matrix4TransformVector3_C(const float* m, const surf_vector3& v) {
    surf_vector3 output;
    output.x = v.x * m[0 + 0*4] +
               v.y * m[0 + 1*4] +
               v.z * m[0 + 2*4] +
                m[0 + 3*4];
    
    output.y = v.x * m[1 + 0*4] +
               v.y * m[1 + 1*4] +
               v.z * m[1 + 2*4] +
                m[1 + 3*4];
    
    output.z = v.x * m[2 + 0*4] +
               v.y * m[2 + 1*4] +
               v.z * m[2 + 2*4] +
                m[2 + 3*4];
    
    float w = v.x * m[3 + 0*4] +
              v.y * m[3 + 1*4] +
              v.z * m[3 + 2*4] +
              m[3 + 3*4];
    
    if (w != (float) 0.0)
    {
        output.x /= w;
        output.y /= w;
        output.z /= w;
    }
    return output;
}

void (*FAST_Matrix4Mul)(const float* b, const float* a, float* output) = &FAST_Matrix4Mul_C;
void (*FAST_Matrix4MulVector4)(const float* m, const float* v, float* output) = &FAST_Matrix4MulVector4_C;
surf_vector3 (*FAST_Matrix4TransformVector3)(const float* m, const surf_vector3& v) = &FAST_Matrix4TransformVector3_C;

#ifdef SURF_USE_NEON
surf_vector3 FAST_Matrix4TransformVector3_NEON(const float* m, const surf_vector3& v);
void FAST_Matrix4MulVector4_NEON(const float* m, const float* v, float* output);
void FAST_Matrix4Mul_NEON(const float* a, const float* b, float* output);
#endif

void initialize_neon() {
#ifdef SURF_USE_NEON
    if (surf_math_used_neon()) {
        surf_info() << "[surf_math] use neon";
        FAST_Matrix4Mul = FAST_Matrix4Mul_NEON;
        FAST_Matrix4MulVector4 = FAST_Matrix4MulVector4_NEON;
        FAST_Matrix4TransformVector3 = FAST_Matrix4TransformVector3_NEON;
    }
    else 
    {
        surf_info() << "[surf_math] neon is not used";
    }
#endif
}

std::pair<bool, surf_val> surf_math::intersects(const surf::surf_ray& ray, const surf::surf_bounding_sphere& sphere, bool discard_inside)
{
    const surf_vector3& raydir = ray.get_direction();
    // Adjust ray origin relative to sphere center
    const surf_vector3& rayorig = ray.get_origin() - sphere.get_center();
    surf_val radius = sphere.get_radius();

    // Check origin inside first
    if (rayorig.squared_length() <= radius * radius && discard_inside)
    {
        return std::pair<bool, surf_val>(true, (surf_val)0);
    }

    // Mmm, quadratics
    // Build coeffs which can be used with std quadratic solver
    // ie t = (-b +/- sqrt(b*b + 4ac)) / 2a
    surf_val a = raydir.dot(raydir);
    surf_val b = 2 * rayorig.dot(raydir);
    surf_val c = rayorig.dot(rayorig) - radius*radius;

    // Calc determinant
    surf_val d = (b*b) - (4 * a * c);
    if (d < 0)
    {
        // No intersection
        return std::pair<bool, surf_val>(false, (surf_val)0);
    }
    else
    {
        // BTW, if d=0 there is one intersection, if d > 0 there are 2
        // But we only want the closest one, so that's ok, just use the
        // '-' version of the solver
        surf_val t = ( -b - std::sqrt(d) ) / (2 * a);
        if (t < 0)
            t = ( -b + std::sqrt(d) ) / (2 * a);
        return std::pair<bool, surf_val>(true, (surf_val)t);
    }
}

std::pair<bool, surf_val> surf_math::intersects(const surf_ray& ray, const surf_aabb& box)
{
    if (box.is_empty()) return std::pair<bool, surf_val>(false, (surf_val)0);

    surf_val lowt = 0.0f;
    surf_val t;
    bool hit = false;
    surf_vector3 hitpoint;
    const surf_vector3& min = box.far_left_bottom();
    const surf_vector3& max = box.near_right_top();
    const surf_vector3& rayorig = ray.get_origin();
    const surf_vector3& raydir = ray.get_direction();

    // Check origin inside first
    if ( rayorig > min && rayorig < max )
    {
        return std::pair<bool, surf_val>(true, (surf_val)0);
    }

    // Check each face in turn, only check closest 3
    // Min x
    if (rayorig.x <= min.x && raydir.x > 0)
    {
        t = (min.x - rayorig.x) / raydir.x;
        if (t >= 0)
        {
            // Substitute t back into ray and check bounds and dist
            hitpoint = rayorig + raydir * t;
            if (hitpoint.y >= min.y && hitpoint.y <= max.y &&
                hitpoint.z >= min.z && hitpoint.z <= max.z &&
                (!hit || t < lowt))
            {
                hit = true;
                lowt = t;
            }
        }
    }
    // Max x
    if (rayorig.x >= max.x && raydir.x < 0)
    {
        t = (max.x - rayorig.x) / raydir.x;
        if (t >= 0)
        {
            // Substitute t back into ray and check bounds and dist
            hitpoint = rayorig + raydir * t;
            if (hitpoint.y >= min.y && hitpoint.y <= max.y &&
                hitpoint.z >= min.z && hitpoint.z <= max.z &&
                (!hit || t < lowt))
            {
                hit = true;
                lowt = t;
            }
        }
    }
    // Min y
    if (rayorig.y <= min.y && raydir.y > 0)
    {
        t = (min.y - rayorig.y) / raydir.y;
        if (t >= 0)
        {
            // Substitute t back into ray and check bounds and dist
            hitpoint = rayorig + raydir * t;
            if (hitpoint.x >= min.x && hitpoint.x <= max.x &&
                hitpoint.z >= min.z && hitpoint.z <= max.z &&
                (!hit || t < lowt))
            {
                hit = true;
                lowt = t;
            }
        }
    }
    // Max y
    if (rayorig.y >= max.y && raydir.y < 0)
    {
        t = (max.y - rayorig.y) / raydir.y;
        if (t >= 0)
        {
            // Substitute t back into ray and check bounds and dist
            hitpoint = rayorig + raydir * t;
            if (hitpoint.x >= min.x && hitpoint.x <= max.x &&
                hitpoint.z >= min.z && hitpoint.z <= max.z &&
                (!hit || t < lowt))
            {
                hit = true;
                lowt = t;
            }
        }
    }
    // Min z
    if (rayorig.z <= min.z && raydir.z > 0)
    {
        t = (min.z - rayorig.z) / raydir.z;
        if (t >= 0)
        {
            // Substitute t back into ray and check bounds and dist
            hitpoint = rayorig + raydir * t;
            if (hitpoint.x >= min.x && hitpoint.x <= max.x &&
                hitpoint.y >= min.y && hitpoint.y <= max.y &&
                (!hit || t < lowt))
            {
                hit = true;
                lowt = t;
            }
        }
    }
    // Max z
    if (rayorig.z >= max.z && raydir.z < 0)
    {
        t = (max.z - rayorig.z) / raydir.z;
        if (t >= 0)
        {
            // Substitute t back into ray and check bounds and dist
            hitpoint = rayorig + raydir * t;
            if (hitpoint.x >= min.x && hitpoint.x <= max.x &&
                hitpoint.y >= min.y && hitpoint.y <= max.y &&
                (!hit || t < lowt))
            {
                hit = true;
                lowt = t;
            }
        }
    }
    return std::pair<bool, surf_val>(hit, (surf_val)lowt);
}

std::pair<bool, surf_val> surf_math::intersects(const surf_ray& ray, const surf_vector3& v0, const surf_vector3& v1, const surf_vector3& v2)
{
    surf_vector3 v0v1 = v1 - v0;
    surf_vector3 v0v2 = v2 - v0;
    surf_vector3 pvec = surf_vector3::cross(ray.get_direction(), v0v2);
    surf_val det = v0v1.dot(pvec);
    
    static const surf::surf_val EPSILON = 0.000001;
    if(std::abs(det) < EPSILON)
        return std::pair<bool,surf_val>(false, (surf_val)0);
    
    surf_val invDet = 1 / det;
    surf_vector3 tvec = ray.get_origin() - v0;
    surf_val u = tvec.dot(pvec) * invDet;
    if(u < 0 || u > 1)
        return std::pair<bool,surf_val>(false, (surf_val)0);
    
    surf_vector3 qvec = surf_vector3::cross(tvec, v0v1);
    surf_val v = ray.get_direction().dot(qvec) * invDet;
    if(v < 0 || u + v > 1)
       return std::pair<bool,surf_val>(false, (surf_val)0);
    
    surf_val t = v0v2.dot(qvec) * invDet;
    return std::pair<bool,surf_val>(true, t);
}

std::pair<bool, surf_val> surf_math::intersects(const surf_ray& ray, const surf_vector4& plane)
{
    const surf::surf_val EPSILON = std::numeric_limits<surf_val>::epsilon();
    const surf::surf_val ZERO = 0.0f;
    
    const surf_vector3 normal(plane.x, plane.y, plane.z);
    
    // if the ray's origin is on the plane then the distance is zero
    const surf::surf_val alpha = normal.dot(ray.get_origin()) + plane.w;
    if(std::abs(alpha) < EPSILON)
        return std::make_pair(true, ZERO);

    
    // if the dot product of the plane's normal and this ray's direction is zero,
    // then the ray is parallel to the plane and does not intersect it
    const surf::surf_val dot = normal.dot(ray.get_direction());
    if(dot == ZERO)
        return std::make_pair(false, ZERO);
    
    // calculate the distance along the ray's direction vector to the point where
    // the ray intersects the plane (if it is negative the plane is behind the ray)
    const surf::surf_val distance = -alpha / dot;
    if(distance < ZERO)
        return std::make_pair(false, ZERO);
    
    return std::make_pair(true, distance);
}

// Simplified SAT implementation (Separate Axis Theorem) only for bottomn rectangles of obb.
// Polygons should be convex in CW or CCW order. Might fail if polygon exactly coinsides with each other (untested).
bool surf_math::polygon_intersection_test(std::vector<surf_point>& polygon_a, std::vector<surf_point>& polygon_b)
{
    for (int i = 0; i < 2; i++)
    {
        std::vector<surf_point> polygon = i == 0 ? polygon_a : polygon_b;
        
        for(int i1 = 0; i1 < polygon.size(); i1++)
        {
            int i2 = (i1 + 1) % polygon.size();
            surf_point p1 = polygon[i1];
            surf_point p2 = polygon[i2];
            
            surf_point normal(p2.y - p1.y, p2.x - p1.x);
            
            surf_val min_a = std::numeric_limits<float>::max();
            surf_val max_a = std::numeric_limits<float>::min();
            
            for (int p = 0; p < polygon_a.size(); p++)
            {
                surf_val projected =  normal.x * polygon_a[p].x + normal.y + polygon_a[p].y;
                if(projected < min_a) min_a = projected;
                if(projected > max_a) max_a = projected;
            }
            
            surf_val min_b = std::numeric_limits<float>::max();
            surf_val max_b = std::numeric_limits<float>::min();
           
            for (int p = 0; p < polygon_b.size(); p++)
            {
                surf_val projected =  normal.x * polygon_b[p].x + normal.y + polygon_b[p].y;
                if(projected < min_b) min_b = projected;
                if(projected > max_b) max_b = projected;
            }
            
            if(max_a < min_b || max_b < min_a)
                return false;
        }
    }
    
    return true;
}

END_NAMESPACE_SURF
