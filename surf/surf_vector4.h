#ifndef SURF_VECTOR4_H_INCLUDED
#define SURF_VECTOR4_H_INCLUDED


#include "surf_defs.h"
#include "surf_vector3.h"

NAMESPACE_SURF



    struct surf_vector3;

    struct surf_vector4;

    struct surf_matrix2x2;

    //struct Matrix3f;

    struct surf_matrix4x4;


   
    ///  4D vector
    struct surf_vector4
    {
   
            float x;
            float y;
            float z;
            float w;

            surf_vector4() : x(0), y(0), z(0), w(0) { }
            explicit surf_vector4(const surf_vector2 &copy) { x = copy.x; y = copy.y; z = 0; w = 0; }
            explicit surf_vector4(const surf_vector3 &copy) { x = copy.x; y = copy.y; z = copy.z; w = 0; }
            explicit surf_vector4(const surf_vector3 &copy, float p4) { x = copy.x; y = copy.y; z = copy.z; w = p4; }
            surf_vector4( float p1, float p2 , float p3 , float p4 ) : x(p1), y(p2), z(p3), w(p4) { }

            /// \brief Normalizes a vector (not taking into account the w ordinate)
            ///
            /// Operates in the native datatype
            /// \param vector = The vector to use
            /// \return the normalized vector
            static surf_vector4 normalize3(const surf_vector4 &vector);

            /// \brief Normalizes a vector (taking into account the w ordinate)
            ///
            /// Operates in the native datatype
            /// \param vector = The vector to use
            /// \return the normalized vector
            static surf_vector4 normalize4(const surf_vector4 &vector);

            /// \brief Dot products between two vectors (not taking into account the w ordinate).
            ///
            /// Operates in the native datatype
            ///
            /// \param vector1 First vector used for the dot product.
            /// \param vector2 Second vector used for the dot product.
            /// \return The resulting dot product of the two vectors.
            static float dot3(const surf_vector4& vector1, const surf_vector4& vector2) { return vector1.x*vector2.x + vector1.y*vector2.y + vector1.z*vector2.z; }

            /// \brief Dot products between two vectors (taking into account the w ordinate).
            ///
            /// Operates in the native datatype
            ///
            /// \param vector1 First vector used for the dot product.
            /// \param vector2 Second vector used for the dot product.
            /// \return The resulting dot product of the two vectors.
            static float dot4(const surf_vector4& vector1, const surf_vector4& vector2) { return vector1.x*vector2.x + vector1.y*vector2.y + vector1.z*vector2.z + vector1.w*vector2.w; }

            /// \brief Calculate the cross product between two vectors (not taking into account the w ordinate).
            ///
            /// \vector1 = The first vector
            /// \vector2 = The second vector
            /// \return = Cross product
            static surf_vector4 cross3(const surf_vector4& vector1, const surf_vector4& vector2);

            /// \brief Rotate a vector around an axis. Same as glRotate[f|d](angle, a);
            ///
            /// Not taking into account the w ordinate\n
            ///  The w ordinate is not modified
            ///
            /// \param vector = The vector to use
            /// \param angle Angle to rotate
            /// \param axis Rotation axis.
            /// \return The rotated vector
            static surf_vector4 rotate3(const surf_vector4& vector, float angle, const surf_vector4& axis);

            /// \brief Rounds all components on a vector.
            ///
            /// Includes the w ordinate\n
            /// Uses Asymmetric Arithmetic Rounding
            /// \param vector = The vector to use
            /// \return The rounded vector
            static surf_vector4 round(const surf_vector4& vector);

  
    public:
            /// \brief Returns the length (magnitude) of this vector (not taking into account the w ordinate).
            ///
            /// Operates in the native datatype
            ///
            /// \return the length of the vector */
            float length3() const;

            /// \brief Returns the length (magnitude) of this vector (taking into account the w ordinate).
            ///
            /// Operates in the native datatype
            ///
            /// \return the length of the vector */
            float length4() const;

            /// \brief Normalizes this vector (not taking into account the w ordinate)
            ///
            /// Operates in the native datatype
            /// \return reference to this object
            surf_vector4 &normalize3();

            /// \brief Normalizes this vector (taking into account the w ordinate)
            ///
            /// Operates in the native datatype
            /// \return reference to this object
            surf_vector4 &normalize4();

            /// \brief Dot products this vector with an other vector (not taking into account the w ordinate).
            ///
            /// Operates in the native datatype
            ///
            /// \param vector Second vector used for the dot product.
            /// \return The resulting dot product of the two vectors.
            float dot3(const surf_vector4& vector) const {return x*vector.x + y*vector.y + z*vector.z;}

            /// \brief Dot products this vector with an other vector (taking into account the w ordinate).
            ///
            /// Operates in the native datatype
            ///
            /// \param vector Second vector used for the dot product.
            /// \return The resulting dot product of the two vectors.
            float dot4(const surf_vector4& vector) const {return x*vector.x + y*vector.y + z*vector.z + w*vector.w;}

            /// \brief Calculate the angle between this vector and an other vector (not taking into account the w ordinate).
            ///
            /// \param vector = Second vector used to calculate angle.
            ///
            /// \return The angle between the two vectors.
            float angle3(const surf_vector4& vector) const;

            /// \brief Calculate the distance between this vector and an other vector (not taking into account the w ordinate).
            ///
            /// \param vector = Second vector used to calculate distance.
            ///
            /// \return The distance between the two vectors.
            float distance3(const surf_vector4& vector) const;

            /// \brief Calculate the distance between this vector and an other vector (taking into account the w ordinate).
            ///
            /// \param vector = Second vector used to calculate distance.
            ///
            /// \return The distance between the two vectors.
            float distance4(const surf_vector4& vector) const;

            /// \brief Calculate the cross product between this vector and an other vector (not taking into account the w ordinate).
            ///
            /// Operates in the native datatype
            ///
            /// \param vector Second vector used to perform the calculation.
            /// \return reference to this object
            surf_vector4 &cross3(const surf_vector4& vector);

            /// \brief Rotate this vector around an axis. Same as glRotate[f|d](angle, a);
            ///
            /// Not taking into account the w ordinate\n
            ///  The w ordinate is not modified
            ///
            /// \param angle Angle to rotate
            /// \param axis Rotation axis.
            /// \return reference to this object
            surf_vector4 &rotate3(float angle, const surf_vector4& axis);

            /// \brief Rounds all components on this vector.
            ///
            /// Includes the w ordinate\n
            /// Uses Asymmetric Arithmetic Rounding
            /// \return reference to this object
            surf_vector4 &round();

  
    public:
        
            /// \brief += operator.
            void operator += (const surf_vector4& vector) { x+= vector.x; y+= vector.y; z+= vector.z; w+= vector.w; }

            /// \brief += operator.
            void operator += ( float value) { x+= value; y+= value; z+= value; w+= value; }

            /// \brief + operator.
            surf_vector4 operator + (const surf_vector4& vector) const {return surf_vector4(vector.x + x, vector.y + y, vector.z + z, vector.w + w);}

            /// \brief + operator.
            surf_vector4 operator + (float value) const {return surf_vector4(value + x, value + y, value + z, value + w);}

            /// \brief -= operator.
            void operator -= (const surf_vector4& vector) { x-= vector.x; y-= vector.y; z-= vector.z; w-= vector.w; }

            /// \brief -= operator.
            void operator -= ( float value) { x-= value; y-= value; z-= value; w-= value; }

            /// \brief - operator.
            surf_vector4 operator - (const surf_vector4& vector) const {return surf_vector4(x - vector.x, y - vector.y, z - vector.z, w - vector.w);}

            /// \brief - operator.
            surf_vector4 operator - (float value) const {return surf_vector4(x - value, y - value, z - value, w - value);}

            /// \brief *= operator.
            void operator *= (const surf_vector4& vector) { x*= vector.x; y*= vector.y; z*= vector.z; w*= vector.w; }

            /// \brief *= operator.
            void operator *= ( float value) { x*= value; y*= value; z*= value; w*= value; }

            /// \brief * operator.
            surf_vector4 operator * (const surf_vector4& vector) const {return surf_vector4(vector.x * x, vector.y * y, vector.z * z, vector.w * w);}

            /// \brief * operator.
            surf_vector4 operator * (float value) const {return surf_vector4(value * x, value * y, value * z, value * w);}

            /// \brief /= operator.
            void operator /= (const surf_vector4& vector) { x/= vector.x; y/= vector.y; z/= vector.z; w/= vector.w; }

            /// \brief /= operator.
            void operator /= ( float value) { x/= value; y/= value; z/= value; w/= value; }

            /// \brief / operator.
            surf_vector4 operator / (const surf_vector4& vector) const {return surf_vector4(x / vector.x, y / vector.y, z / vector.z, w / vector.w);}

            /// \brief / operator.
            surf_vector4 operator / (float value) const {return surf_vector4(x / value, y / value, z / value, w / value);}

            /// \brief = operator.
            surf_vector4 &operator = (const surf_vector4& vector) { x = vector.x; y = vector.y; z = vector.z; w = vector.w; return *this; }

            /// \brief == operator.
            bool operator == (const surf_vector4& vector) const {return ((x == vector.x) && (y == vector.y) && (z == vector.z) && (w == vector.w));}

            /// \brief != operator.
            bool operator != (const surf_vector4& vector) const {return ((x != vector.x) || (y != vector.y) || (z != vector.z) || (w != vector.w));}
    };



   















    inline float surf_vector4::length3() const {return std::sqrt(x*x+y*y+z*z);}


    inline float surf_vector4::length4() const {return std::sqrt(x*x+y*y+z*z+w*w);}

    inline surf_vector4 &surf_vector4::normalize3()
    {
            float f = length3();
            if (f!=0)
            {
                    x /= f;
                    y /= f;
                    z /= f;
            }
            return *this;
    }

    inline surf_vector4 surf_vector4::normalize3(const surf_vector4& vector)
    {
            surf_vector4 dest(vector);
            dest.normalize3();
            return dest;
    }

    inline surf_vector4 &surf_vector4::normalize4()
    {
            float f = length4();
            if (f!=0)
            {
                    x /= f;
                    y /= f;
                    z /= f;
                    w /= f;
            }
            return *this;
    }

    inline surf_vector4 surf_vector4::normalize4(const surf_vector4& vector)
    {
            surf_vector4 dest(vector);
            dest.normalize4();
            return dest;
    }

    inline float surf_vector4::angle3(const surf_vector4& v) const
    {
		return acos(dot3(v)/(length3()*v.length3()));
    }

    inline float surf_vector4::distance3(const surf_vector4 &vector) const
    {
            float value_x, value_y, value_z;
            value_x = x - vector.x;
            value_y = y - vector.y;
            value_z = z - vector.z;
		return sqrt(value_x*value_x + value_y*value_y+value_z*value_z);
    }




    inline float surf_vector4::distance4(const surf_vector4 &vector) const
    {
            float value_x, value_y, value_z, value_w;
            value_x = x - vector.x;
            value_y = y - vector.y;
            value_z = z - vector.z;
            value_w = w - vector.w;
		return sqrt(value_x*value_x + value_y*value_y+value_z*value_z+value_w*value_w);
    }

    inline surf_vector4 surf_vector4::cross3(const surf_vector4& v1, const surf_vector4& v2)
    {
            surf_vector4 tmp = surf_vector4(v1.y * v2.z - v1.z * v2.y,
                                      v1.z * v2.x - v1.x * v2.z,
                                      v1.x * v2.y - v1.y * v2.x, 0);
            return tmp;
    }

    inline surf_vector4 &surf_vector4::cross3(const surf_vector4& v)
    {
            *this = cross3(*this, v);
            return *this;
    }

    // Same as glRotate[f/d](angle, a);
    inline surf_vector4 &surf_vector4::rotate3(float angle_, const surf_vector4& a)
    {
            surf_vector4 tmp = surf_vector4();

		float s = sin(angle_);
		float c = cos(angle_);

            tmp.x =  (x*(a.x*a.x*(1.0f-c)+c)     + y*(a.x*a.y*(1.0f-c)-a.z*s) + z*(a.x*a.z*(1.0f-c)+a.y*s));
            tmp.y =  (x*(a.y*a.x*(1.0f-c)+a.z*s) + y*(a.y*a.y*(1.0f-c)+c)     + z*(a.y*a.z*(1.0f-c)-a.x*s));
            tmp.z =  (x*(a.x*a.z*(1.0f-c)-a.y*s) + y*(a.y*a.z*(1.0f-c)+a.x*s) + z*(a.z*a.z*(1.0f-c)+c));
            *this = tmp;
            return *this;
    }

    inline surf_vector4 surf_vector4::rotate3(const surf_vector4& vector, float angle_, const surf_vector4& a)
    {
            surf_vector4 dest(vector);
            dest.rotate3(angle_, a);
            return dest;
    }

    inline surf_vector4 &surf_vector4::round()
    {
            x = floor(x+0.5f);
            y = floor(y+0.5f);
            z = floor(z+0.5f);
            w = floor(w+0.5f);
            return *this;
    }

    inline surf_vector4 surf_vector4::round(const surf_vector4& vector)
    {
            surf_vector4 dest(vector);
            dest.round();
            return dest;
    }


//    inline surf_vector3::surf_vector3(const surf_vector4 &copy) {
//          x = copy.x; y = copy.y; z = copy.z;
//    }

END_NAMESPACE_SURF

#endif /*SURF_VECTOR4_H_INCLUDED*/
