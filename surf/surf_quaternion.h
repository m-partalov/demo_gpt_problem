#ifndef SURF_QUATERNION_H_INCLUDED
#define SURF_QUATERNION_H_INCLUDED


#include "surf_defs.h"
#include "surf_math.h"
#include "surf_vector3.h"
#include "surf_matrix3.h"
#include "surf_matrix4.h"

NAMESPACE_SURF

struct surf_quaternion
{
    surf_val x;
    surf_val y;
    surf_val z;
    surf_val w;
    surf_quaternion():x(0), y(0), z(0), w(1) {} //Without rotate
    
    surf_quaternion(const surf_quaternion& q):x(q.x), y(q.y), z(q.z), w(q.w){}
    
    surf_quaternion(surf_val x, surf_val y, surf_val z, surf_val w):x(x), y(y), z(z), w(w){}
    
    // Fill quaternion
    void set(surf_val x, surf_val y, surf_val z, surf_val w);
    
    // Scale quaternion
    // v - scale factor
    void scale(surf_val v);
    
    bool empty();
    
    // Get quaternion from matrix
    void from_matrix(const surf_matrix3x3&);
    void from_matrix(const surf_matrix4x4&);
    
    // Decompose
    void decompose(const surf_matrix3x3& mat);
    void decompose(const surf_matrix4x4& mat);
    
    // Get matrix rotate from quaternion
    surf_matrix4x4 to_matrix4x4() const;
    
    // Functions
    static surf_val dot(const surf_quaternion& x, const surf_quaternion& y);
    static surf_quaternion conjugate(const surf_quaternion& q);
    static surf_quaternion inverse(const surf_quaternion& q);
    static surf_quaternion slerp(const surf_quaternion & x, const surf_quaternion & y, surf_val a);
    
    // Operators
    surf_quaternion& operator*=(surf_val v);
    surf_quaternion& operator/=(surf_val v);

private:
    template<typename T>
    void from_matrix_impl(const T& mtx, const int col_count){
        const surf_val* m = mtx.matrix;
        surf_val tr = m[0 + 0 * col_count] + m[1 + 1  * col_count] + m[2 + 2  * col_count];// trace of martix
        if (tr > 0.0f){     // if trace positive than "w" is biggest component
            set( m[1 + 2 * col_count] - m[2 + 1  * col_count], m[2 + 0  * col_count] - m[0 + 2  * col_count], m[0 + 1  * col_count] - m[1 + 0  * col_count], tr+1.0f );
            scale( 0.5f/(float)sqrt( w ) );     // "w" contain the "norm * 4"
        }else                 // Some of vector components is bigger
            if( (m[0 + 0 * col_count] > m[1 + 1 * col_count] ) && ( m[0 + 0 * col_count] > m[2 + 2 * col_count]) ) {
                set( 1.0f + m[0 + 0 * col_count] - m[1 + 1 * col_count] - m[2 + 2 * col_count], m[1 + 0 * col_count] + m[0 + 1 * col_count],
                    m[2 + 0 * col_count] + m[0 + 2 * col_count], m[1 + 2 * col_count] - m[2 + 1 * col_count] );
                scale( 0.5f/(float)sqrt( x ) );
            }else
                if ( m[1 + 1 * col_count] > m[2 + 2 * col_count] ){
                    set( m[1 + 0 * col_count] + m[0 + 1 * col_count], 1.0f + m[1 + 1 * col_count] - m[0 + 0 * col_count] - m[2 + 2 * col_count],
                        m[2 + 1 * col_count] + m[1 + 2 * col_count], m[2 + 0 * col_count] - m[0 + 2 * col_count] );
                    scale( 0.5f/(float)sqrt( y ) );
                }else{
                    set( m[2 + 0 * col_count] + m[0 + 2 * col_count], m[2 + 1 * col_count] + m[1 + 2 * col_count],
                        1.0f + m[2 + 2 * col_count] - m[0 + 0 * col_count] - m[1 + 1 * col_count], m[0 + 1 * col_count] - m[1 + 0 * col_count] );
                    scale( 0.5f/(float)sqrt( z ) );
                    
                }
    }
    template<typename T>
    void from_matrix_impl2(const T& mtx, const int col_count){
        const float* m = mtx.matrix;
        surf_val fourXSquaredMinus1 = m[0 + 0 * col_count] - m[1 + 1 * col_count] - m[2 + 2 * col_count];
        surf_val fourYSquaredMinus1 = m[1 + 1 * col_count] - m[0 + 0 * col_count] - m[2 + 2 * col_count];
        surf_val fourZSquaredMinus1 = m[2 + 2 * col_count] - m[0 + 0 * col_count] - m[1 + 1 * col_count];
        surf_val fourWSquaredMinus1 = m[0 + 0 * col_count] + m[1 + 1 * col_count] + m[2 + 2 * col_count];
        
        int biggestIndex = 0;
        surf_val fourBiggestSquaredMinus1 = fourWSquaredMinus1;
        if(fourXSquaredMinus1 > fourBiggestSquaredMinus1)
        {
            fourBiggestSquaredMinus1 = fourXSquaredMinus1;
            biggestIndex = 1;
        }
        if(fourYSquaredMinus1 > fourBiggestSquaredMinus1)
        {
            fourBiggestSquaredMinus1 = fourYSquaredMinus1;
            biggestIndex = 2;
        }
        if(fourZSquaredMinus1 > fourBiggestSquaredMinus1)
        {
            fourBiggestSquaredMinus1 = fourZSquaredMinus1;
            biggestIndex = 3;
        }
        
        surf_val biggestVal = sqrt(fourBiggestSquaredMinus1 + surf_val(1)) * surf_val(0.5);
        surf_val mult = static_cast<surf_val>(0.25) / biggestVal;
        
        switch(biggestIndex)
        {
            case 0:
                w = biggestVal;
                x = (m[1 + 2 * col_count] - m[2 + 1 * col_count]) * mult;
                y = (m[2 + 0 * col_count] - m[0 + 2 * col_count]) * mult;
                z = (m[0 + 1 * col_count] - m[1 + 0 * col_count]) * mult;
                break;
            case 1:
                w = (m[1 + 2 * col_count] - m[2 + 1 * col_count]) * mult;
                x = biggestVal;
                y = (m[0 + 1 * col_count] + m[1 + 0 * col_count]) * mult;
                z = (m[2 + 0 * col_count] + m[0 + 2 * col_count]) * mult;
                break;
            case 2:
                w = (m[2 + 0 * col_count] - m[0 + 2 * col_count]) * mult;
                x = (m[0 + 1 * col_count] + m[1 + 0 * col_count]) * mult;
                y = biggestVal;
                z = (m[1 + 2 * col_count] + m[2 + 1 * col_count]) * mult;
                break;
            case 3:
                w = (m[0 + 1 * col_count] - m[1 + 0 * col_count]) * mult;
                x = (m[2 + 0 * col_count] + m[0 + 2 * col_count]) * mult;
                y = (m[1 + 2 * col_count] + m[2 + 1 * col_count]) * mult;
                z = biggestVal;
                break;
                
            default:                                        // Silence a -Wswitch-default warning in GCC. Should never actually get here. Assert is just for sanity.
                assert(false);
                break;
        }
    }
    template<typename T>
    void decompose_impl(const T& mtx, const int col_count){
        const float* m = mtx.matrix;
        surf_val s, t;
        
        t = m[0 + 0 * col_count] + m[1 + 1 * col_count] + m[2 + 2 * col_count] + static_cast<surf_val>(1);
        
        if(t > static_cast<surf_val>(1e-4))
        {
            s = static_cast<surf_val>(0.5) / sqrt(t);
            w = static_cast<surf_val>(0.25) / s;
            x = (m[2 + 1 * col_count] - m[1 + 2 * col_count]) * s;
            y = (m[0 + 2 * col_count] - m[2 + 0 * col_count]) * s;
            z = (m[1 + 0 * col_count] - m[0 + 1 * col_count]) * s;
        }
        else if(m[0 + 0 * col_count] > m[1 + 1 * col_count] && m[0 + 0 * col_count] > m[2 + 2 * col_count])
        {
            s = sqrt (static_cast<surf_val>(1) + m[0 + 0 * col_count] - m[1 + 1 * col_count] - m[2 + 2 * col_count]) * static_cast<surf_val>(2); // S=4*qx
            x = static_cast<surf_val>(0.25) * s;
            y = (m[0 + 1 * col_count] + m[1 + 0 * col_count]) / s;
            z = (m[0 + 2 * col_count] + m[2 + 0 * col_count]) / s;
            w = (m[2 + 1 * col_count] - m[1 + 2 * col_count]) / s;
        }
        else if(m[1 + 1 * col_count] > m[2 + 2 * col_count])
        {
            s = sqrt (static_cast<surf_val>(1) + m[1 + 1 * col_count] - m[0 + 0 * col_count] - m[2 + 2 * col_count]) * static_cast<surf_val>(2); // S=4*qy
            x = (m[0 + 1 * col_count] + m[1 + 0 * col_count]) / s;
            y = static_cast<surf_val>(0.25) * s;
            z = (m[1 + 2 * col_count] + m[2 + 1 * col_count]) / s;
            w = (m[0 + 2 * col_count] - m[2 + 0 * col_count]) / s;
        }
        else
        {
            s = sqrt(static_cast<surf_val>(1) + m[2 + 2 * col_count] - m[0 + 0 * col_count] - m[1 + 1 * col_count]) * static_cast<surf_val>(2); // S=4*qz
            x = (m[0 + 2 * col_count] + m[2 + 0 * col_count]) / s;
            y = (m[1 + 2 * col_count] + m[2 + 1 * col_count]) / s;
            z = static_cast<surf_val>(0.25) * s;
            w = (m[1 + 0 * col_count] - m[0 + 1 * col_count]) / s;
        }
    }
};

inline void surf_quaternion::set(surf_val x, surf_val y, surf_val z, surf_val w) {
    this->x = x;
    this->y = y;
    this->z = z;
    this->w = w;
}

inline void surf_quaternion::scale(surf_val v) {
    this->x = this->x * v;
    this->y = this->y * v;
    this->z = this->z * v;
    this->w = this->w * v;
}

inline bool surf_quaternion::empty(){
    return x == 0 && y == 0 && z == 0 && w == 1;
}

inline surf_quaternion& surf_quaternion::operator*=(surf_val v){
    scale(v);
    return *this;
}

inline surf_quaternion& surf_quaternion::operator/=(surf_val v){
    scale(1.0f / v);
    return *this;
}

inline surf_vector3 operator*(surf_quaternion const & q, surf_vector3 const & v){
    surf_vector3 const QuatVector(q.x, q.y, q.z);
    surf_vector3 const uv(surf_vector3::cross(QuatVector, v));
    surf_vector3 const uuv(surf_vector3::cross(QuatVector, uv));
    return v + ((uv * q.w) + uuv) * static_cast<surf_val>(2);
}

inline surf_quaternion operator*(surf_quaternion const & q, surf_val const & v){
	return surf_quaternion(q) *= v;
}

inline surf_vector3 operator*(surf_vector3 const & v, surf_quaternion const & q){
    return surf_quaternion::inverse(q) * v;
}

inline surf_quaternion operator-(const surf_quaternion & x){
	return surf_quaternion(-x.x, -x.y, -x.z, -x.w);
}

inline surf_vector4 operator*(surf_quaternion const & q, surf_vector4 const & v){
    surf_vector3 vec3 = q * surf_vector3(v.x, v.y, v.z);
    return surf_vector4(vec3.x, vec3.y, vec3.z, v.w);
}

inline surf_vector4 operator*(surf_vector4 const & v, surf_quaternion const & q){
    return surf_quaternion::inverse(q) * v;
}

inline surf_quaternion operator/(surf_quaternion const & q, surf_val const & v){
    return surf_quaternion(q.x / v, q.y / v, q.z / v, q.w / v);
}

inline surf_quaternion surf_quaternion::conjugate(const surf_quaternion& q){
    return surf_quaternion(-q.x, -q.y, -q.z, q.w);
}

inline surf_val surf_quaternion::dot(const surf_quaternion& x, const surf_quaternion& y){
    surf_vector4 tmp(x.x * y.x, x.y * y.y, x.z * y.z, x.w * y.w);
    return (tmp.x + tmp.y) + (tmp.z + tmp.w);
}

inline surf_quaternion operator+(const surf_quaternion& x, const surf_quaternion& y){
	return surf_quaternion(x.x + y.x, x.y + y.y, x.z + y.z, x.w + y.w);
}

inline surf_quaternion surf_quaternion::slerp(const surf_quaternion & x, const surf_quaternion & y, surf_val a){

	surf_quaternion z = y;

	surf_val cos_theta = dot(x, y);
	if(cos_theta < math::core::ZERO)
	{
		cos_theta = -cos_theta;
		z = -z;
	}

	if(1.0f - math::core::EPSILON < cos_theta)
	{
		return surf_quaternion(
			math::core::mix(x.x, z.x, a),
			math::core::mix(x.y, z.y, a),
			math::core::mix(x.z, z.z, a),
			math::core::mix(x.w, z.w, a));
	}

	const surf_val angle = acos(cos_theta);
	return (x * std::sin((1.0f - a) * angle) + z * std::sin(a * angle)) / std::sin(angle);
}

inline surf_quaternion surf_quaternion::inverse(const surf_quaternion& q){
    return conjugate(q) / dot(q, q);
}

inline void surf_quaternion::from_matrix(const surf_matrix3x3& mat){
    from_matrix_impl2(mat, 3);
}

inline void surf_quaternion::from_matrix(const surf_matrix4x4& mat){
    from_matrix_impl2(mat, 4);
}

inline void surf_quaternion::decompose(const surf_matrix3x3& mat){
    decompose_impl(mat, 3);
}

inline void surf_quaternion::decompose(const surf_matrix4x4& mat){
    decompose_impl(mat, 4);
}

inline surf_matrix4x4 surf_quaternion::to_matrix4x4() const
{
	surf_matrix4x4 result = surf_matrix4x4::identity;

	surf_val qxx(x * x);
	surf_val qyy(y * y);
	surf_val qzz(z * z);
	surf_val qxz(x * z);
	surf_val qxy(x * y);
	surf_val qyz(y * z);
	surf_val qwx(w * x);
	surf_val qwy(w * y);
	surf_val qwz(w * z);

	result.matrix[0] = 1.0f - 2.0f * (qyy + qzz);
	result.matrix[1] = 2.0f * (qxy + qwz);
	result.matrix[2] = 2.0f * (qxz - qwy);
	result.matrix[3] = 0.0f;

	result.matrix[4] = 2.0f * (qxy - qwz);
	result.matrix[5] = 1.0f - 2.0f * (qxx + qzz);
	result.matrix[6] = 2.0f * (qyz + qwx);
	result.matrix[7] = 0.0f;

	result.matrix[8] = 2.0f * (qxz + qwy);
	result.matrix[9] = 2.0f * (qyz - qwx);
	result.matrix[10] = 1.0f - 2.0f * (qxx + qyy);
	result.matrix[11] = 0.0f;

	result.matrix[12] = 0.0f;
	result.matrix[13] = 0.0f;
	result.matrix[14] = 0.0f;
	result.matrix[15] = 1.0f;

	return result;
}

END_NAMESPACE_SURF

#endif /*SURF_QUATERNION_H_INCLUDED*/
