#ifndef SB_VECTOR3_H_INCLUDED
#define SB_VECTOR3_H_INCLUDED


#include "surf_defs.h"
//#include "surf_math.h"
#include "sstl/sstl_type_info.h"

NAMESPACE_SURF


    


  
    /// \brief 3D vector
    struct surf_vector3
    {
  
            surf_val x;
            surf_val y;
            surf_val z;

            static surf_vector3 up() ;
            static surf_vector3 down() ;
            static surf_vector3 right() ;
            static surf_vector3 left() ;
            static surf_vector3 forward() ;
            static surf_vector3 back() ;
            static surf_vector3 one() ;

            surf_vector3()  : x(0), y(0), z(0) { }
            explicit surf_vector3(const surf_point &copy)  { x = copy.x; y = copy.y; z = 0; }
            
            surf_vector3(const surf_vector3 &copy)  ;

            surf_vector3(surf_val p1, surf_val p2 , surf_val p3)  : x(p1), y(p2), z(p3) { }

            /// \brief Normalizes a vector
            ///
            /// \param vector = Vector to use
            ///
            /// Operates in the native datatype
            static surf_vector3 normalize(const surf_vector3& vector) ;

            /// \brief Dot products between two vectors.
            ///
            /// \return The dot product
            static surf_val dot(const surf_vector3& vector1, const surf_vector3& vector2)  { return vector1.x*vector2.x + vector1.y*vector2.y + vector1.z*vector2.z; }

            /// \brief Calculate the cross product between two vectors.
            ///
            /// \param vector1 = The first vector
            /// \param vector2 = The second vector
            /// \return The cross product
            static surf_vector3 cross(const surf_vector3& vector1, const surf_vector3& vector2) ;

            /// \brief Rotate a vector around an axis. Same as glRotate[f|d](angle, a);
            ///
            /// \param vector = Vector to use
            /// \param angle = Angle to rotate.
            /// \param axis = Rotation axis.
            /// \return The rotated vector
            static surf_vector3 rotate(const surf_vector3& vector, surf_val angle, const surf_vector3& axis) ;

            /// \brief Rounds all components on a vector
            ///
            /// Uses Asymmetric Arithmetic Rounding
            /// \param vector = Vector to use
            /// \return The rounded vector
            static surf_vector3 round(const surf_vector3& vector) ;

			/// \brief Returns the length (magnitude) of this vector.
            ///
            /// Operates in the native datatype
            /// \return the length of the vector
            surf_val length() const ;
        
            surf_val squared_length() const  { return x*x + y*y + z*z; }

            /// \brief Normalizes this vector
            ///
            /// Operates in the native datatype
            /// \return reference to this object
            surf_vector3 &normalize()  {
                surf_val il = 1.0f/length();
                x *= il;
                y *= il;
                z *= il;
                return *this;
            }

            surf_vector3 normalized() const  {
                surf_vector3 res = *this;
                res.normalize();
                return res;
            }

		
            /// \brief Dot products this vector with an other vector.
            ///
            /// Operates in the native datatype
            ///
            /// \param vector Second vector used for the dot product.
            /// \return The resulting dot product of the two vectors.
            surf_val dot(const surf_vector3& vector) const  { return x*vector.x + y*vector.y + z*vector.z; }

            /// \brief Calculate the angle between this vector and an other vector.
            ///
            /// \param vector Second vector used to calculate angle.
            ///
            /// \return The angle between the two vectors.
            surf_val angle(const surf_vector3& vector) const ;

            /// \brief Calculate the distance between this vector and an other vector.
            ///
            /// \param vector = Second vector used to calculate distance.
            ///
            /// \return The distance between the two vectors.
            surf_val distance(const surf_vector3& vector) const ;

            /// \brief Calculate the cross product between this vector and an other vector.
            ///
            /// Operates in the native datatype
            /// \param vector = Second vector used to perform the calculation.
            /// \return reference to this object
            surf_vector3 &cross(const surf_vector3& vector) ;

            /// \brief Rotate this vector around an axis. Same as glRotate[f|d](angle, a);
            ///
            /// \param angle Angle to rotate.
            /// \param axis Rotation axis.
            /// \return reference to this object
            surf_vector3 &rotate(surf_val angle, const surf_vector3& axis) ;
        
        
            /// rotate by y-axis
            surf_vector3 &rotate_y(surf_val angle) ;
        
            surf_vector3 rotated_y(surf_val angle) const  {
                surf_vector3 tmp = *this;
                tmp.rotate_y(angle);
                return tmp;
            }
        
            /// rotate by z-axis
            surf_vector3 &rotate_z(surf_val angle) ;
            
            surf_vector3 rotated_z(surf_val angle) const  {
                surf_vector3 tmp = *this;
                tmp.rotate_z(angle);
                return tmp;
            }

            /// \brief Rounds all components on this vector
            ///
            //// Uses Asymmetric Arithmetic Rounding
            /// \return reference to this object
            surf_vector3 &round();


            /// \brief [] operator
            surf_val & operator[](surf_dword i) { return (&x)[i]; }

            /// \brief [] operator
            const surf_val & operator[](surf_dword i) const { return (&x)[i]; }

            /// \brief += operator.
            void operator += (const surf_vector3& vector)  { x+= vector.x; y+= vector.y; z+= vector.z; }

            /// \brief += operator.
            void operator += ( surf_val value)  { x+= value; y+= value; z+= value; }

            /// \brief + operator.
            surf_vector3 operator + (const surf_vector3& vector) const  {return surf_vector3(vector.x + x, vector.y + y, vector.z + z);}

            /// \brief + operator.
            surf_vector3 operator + (surf_val value) const  {return surf_vector3(value + x, value + y, value + z);}

            /// \brief -= operator.
            void operator -= (const surf_vector3& vector)  { x-= vector.x; y-= vector.y; z-= vector.z; }

            /// \brief -= operator.
            void operator -= ( surf_val value)  { x-= value; y-= value; z-= value; }

            /// \brief - operator.
            surf_vector3 operator - (const surf_vector3& vector) const  {return surf_vector3(x - vector.x, y - vector.y, z - vector.z);}

            /// \brief - operator.
            surf_vector3 operator - (surf_val value) const  {return surf_vector3(x - value, y - value, z - value);}

            /// \brief unary - opertor
            surf_vector3 operator -() const  {return surf_vector3(-x, -y, -z); }

            /// \brief *= operator.
            void operator *= (const surf_vector3& vector)  { x*= vector.x; y*= vector.y; z*= vector.z; }

            /// \brief *= operator.
            void operator *= ( surf_val value)  { x*= value; y*= value; z*= value; }

            /// \brief * operator.
            surf_vector3 operator * (const surf_vector3& vector) const  {return surf_vector3(vector.x * x, vector.y * y, vector.z * z);}

            /// \brief * operator.
            surf_vector3 operator * (surf_val value) const  {return surf_vector3(value * x, value * y, value * z);}

            /// \brief /= operator.
            void operator /= (const surf_vector3& vector)  { x/= vector.x; y/= vector.y; z/= vector.z; }

            /// \brief /= operator.
            void operator /= ( surf_val value)  { x/= value; y/= value; z/= value; }

            /// \brief / operator.
            surf_vector3 operator / (const surf_vector3& vector) const  {return surf_vector3(x / vector.x, y / vector.y, z / vector.z);}

            /// \brief / operator.
            surf_vector3 operator / (surf_val value) const  {return surf_vector3(x / value, y / value, z / value);}

            /// \brief = operator.
            surf_vector3 &operator = (const surf_vector3& vector)  { x = vector.x; y = vector.y; z = vector.z; return *this; }

            /// \brief == operator.
            bool operator == (const surf_vector3& vector) const  {return ((x == vector.x) && (y == vector.y) && (z == vector.z));}

            /// \brief != operator.
            bool operator != (const surf_vector3& vector) const  {return ((x != vector.x) || (y != vector.y) || (z != vector.z));}
        
            /// \brief < operator.
            bool operator < ( const surf_vector3& vector ) const
            {
                if( x < vector.x && y < vector.y && z < vector.z )
                    return true;
                return false;
            }

            /// \brief > operator.
            bool operator > ( const surf_vector3& vector ) const
            {
                if( x > vector.x && y > vector.y && z > vector.z )
                    return true;
                return false;
            }

            /// swizzles
            surf_point xy() const  { return surf_point(x,y); }
    };


    static inline surf_vector3 operator *(const surf_val a, const surf_vector3& b) {
        return surf_vector3(b.x * a, b.y * a, b.z * a);
    }

    inline surf_vector3::surf_vector3(const surf_vector3 &copy) { x = (surf_val) copy.x; y = (surf_val) copy.y; z = (surf_val) copy.z; }




    inline surf_vector3 surf_vector3::up() { return surf_vector3(0.0f, 0.0f, 1.0f); }
    inline surf_vector3 surf_vector3::down() { return surf_vector3(0.0f, 0.0f, -1.0f); }
    inline surf_vector3 surf_vector3::right() { return surf_vector3(1.0f, 0.0f, 0.0f); }
    inline surf_vector3 surf_vector3::left() { return surf_vector3(-1.0f, 0.0f, 0.0f); }
    inline surf_vector3 surf_vector3::forward() { return surf_vector3(0.0f, 1.0f, 0.0f); }
    inline surf_vector3 surf_vector3::back() { return surf_vector3(0.0f, -1.0f, 0.0f); }
    inline surf_vector3 surf_vector3::one() { return surf_vector3(1.0f, 1.0f, 1.0f); }






    inline surf_val surf_vector3::length() const {return std::sqrt(x*x+y*y+z*z);}

    
    inline surf_vector3 surf_vector3::normalize(const surf_vector3& vector)
    {
            surf_vector3 dest(vector);
            dest.normalize();
            return dest;
    }

    inline surf_val surf_vector3::angle(const surf_vector3& v) const
    {
            return acos(dot(v)/(length()*v.length()));
    }

    inline surf_vector3 surf_vector3::cross(const surf_vector3& v1, const surf_vector3& v2)
    {
            surf_vector3 tmp = surf_vector3(v1.y * v2.z - v1.z * v2.y,
                                      v1.z * v2.x - v1.x * v2.z,
                                      v1.x * v2.y - v1.y * v2.x);
            return tmp;
    }

    inline surf_vector3 &surf_vector3::cross(const surf_vector3& v)
    {
            cross(*this, v);
            return *this;
    }

    inline surf_val surf_vector3::distance(const surf_vector3 &vector) const
    {
            surf_val value_x, value_y, value_z;
            value_x = x - vector.x;
            value_y = y - vector.y;
            value_z = z - vector.z;
		return std::sqrt(value_x*value_x + value_y*value_y+value_z*value_z);
    }


    // Same as glRotate[f|d](angle, a);
    inline surf_vector3 &surf_vector3::rotate(surf_val angle_, const surf_vector3& a)
    {
            surf_vector3 tmp = surf_vector3();

			surf_val s = sinf(angle_);
			surf_val c = cosf(angle_);

            tmp.x =  (x*(a.x*a.x*(1.0f-c)+c)     + y*(a.x*a.y*(1.0f-c)-a.z*s) + z*(a.x*a.z*(1.0f-c)+a.y*s));
            tmp.y =  (x*(a.y*a.x*(1.0f-c)+a.z*s) + y*(a.y*a.y*(1.0f-c)+c)     + z*(a.y*a.z*(1.0f-c)-a.x*s));
            tmp.z =  (x*(a.x*a.z*(1.0f-c)-a.y*s) + y*(a.y*a.z*(1.0f-c)+a.x*s) + z*(a.z*a.z*(1.0f-c)+c));
            *this = tmp;
            return *this;
    }

    inline surf_vector3 surf_vector3::rotate(const surf_vector3 &vector, surf_val angle_, const surf_vector3& a)
    {
            surf_vector3 dest(vector);
            dest.rotate(angle_, a);
            return dest;
    }
        
    /// rotate by y-axis
    inline surf_vector3& surf_vector3::rotate_y(surf_val angle_) {
        surf_val s = sin(angle_);
        surf_val c = cos(angle_);
        
        surf_val tmp_x =  x*c + z*s;
        surf_val tmp_z =  -x*s +  z*c;
        x = tmp_x;
        z = tmp_z;
        return *this;
    }
        
    /// rotate by z-axis
    inline surf_vector3& surf_vector3::rotate_z(surf_val angle_) {
        surf_val s = sin(angle_);
        surf_val c = cos(angle_);
        
        surf_val tmp_x =  x*c + y*s;
        surf_val tmp_y =  -x*s +  y*c;
        x = tmp_x;
        y = tmp_y;
        return *this;
    }


    inline surf_vector3 &surf_vector3::round()
    {
            x =  floor(x+0.5f);
            y =  floor(y+0.5f);
            z =  floor(z+0.5f);
            return *this;
    }

    inline surf_vector3 surf_vector3::round(const surf_vector3& vector)
    {
            surf_vector3 dest(vector);
            dest.round();
            return dest;
    }


    inline std::ostream &operator << ( std::ostream &o, surf_vector3 const &p ) {
        return o << "{" << p.x << ", " << p.y << ", " << p.z << "}";
    }

   


END_NAMESPACE_SURF

SSTL_DECLARE_PRIMITIVE_TYPE(surf::surf_vector3)

#endif /*SB_VECTOR3_H_INCLUDED*/
