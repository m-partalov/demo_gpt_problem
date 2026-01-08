#ifndef SURF_MATRIX4_H_INCLUDED
#define SURF_MATRIX4_H_INCLUDED


#include "surf_defs.h"
#include "surf_matrix2.h"
#include "surf_matrix3.h"
#include "surf_vector3.h"
#include "surf_vector4.h"


NAMESPACE_SURF
   
    struct surf_matrix4x4;

	enum EulerOrder {
		EULER_ORDER_XYZ,
		EULER_ORDER_XZY,
		EULER_ORDER_YZX,
		EULER_ORDER_YXZ,
		EULER_ORDER_ZXY,
        EULER_ORDER_ZYX
	};

    extern void (*FAST_Matrix4Mul)(const float* b, const float* a, float* output) ;
    extern void (*FAST_Matrix4MulVector4)(const float* m, const float* v, float* output) ;
    extern surf_vector3 (*FAST_Matrix4TransformVector3)(const float* m, const surf_vector3& v) ;

	struct surf_matrix_3x4_construct_tag {};
	const surf_matrix_3x4_construct_tag surf_matrix_3x4_construct = surf_matrix_3x4_construct_tag();

    /// \brief 4D matrix
    ///
    struct surf_matrix4x4
    {
  
            /// \brief Constructs a 4x4 matrix (!!!non initialized)
            surf_matrix4x4()
            {
//                    for (int i=0; i<16; i++)
//                            matrix[i] = 0;
            }

            /// \brief Constructs a 4x4 matrix (copied)
            surf_matrix4x4(const surf_matrix4x4 &copy)
            {
                    for (int i=0; i<16; i++)
                            matrix[i] = copy.matrix[i];
            }

            /// \brief Constructs a 4x4 matrix (copied from a 2d matrix)
            explicit surf_matrix4x4(const surf_matrix2x2 &copy);

            /// \brief Constructs a 4x4 matrix (copied from a 3d matrix)
            explicit surf_matrix4x4(const surf_matrix3x3 &copy);


            /// \brief Constructs a 4x4 matrix (copied from a array of floats)
            explicit surf_matrix4x4(const float *init_matrix)
            {
                    for (int i=0; i<16; i++)
                            matrix[i] = (float) init_matrix[i];
            }

            /// \brief Constructs a 4x4 matrix from 3x4
            surf_matrix4x4(const float *init_matrix, surf_matrix_3x4_construct_tag);

            /// \brief zero matrix
            static const surf_matrix4x4 null;

            /// \brief identity matrix
            static const surf_matrix4x4 identity;

            /// \brief Create a frustum matrix
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 frustum(float left, float right, float bottom, float top, float z_near, float z_far);

            /// \brief Create a perspective matrix
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 perspective(
                    float field_of_view_y_degrees,
                    float aspect,
                    float z_near,
                    float z_far);

            /// \brief Create a ortho matrix
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 ortho(float left, float right, float bottom, float top, float z_near, float z_far);

            /// \brief Create a ortho_2d matrix
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 ortho_2d(float left, float right, float bottom, float top);

            /// \brief Create a rotation matrix
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            /// \param angle = Angle to rotate by
            /// \param x = Amount to rotate in the X axis
            /// \param y = Amount to rotate in the Y axis
            /// \param z = Amount to rotate in the Z axis
            /// \param normalize = true = Normalize x,y,z before creating rotation matrix
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 rotate(float angle, float x, float y, float z, bool normalize = true);

            /// \brief Create a rotation matrix
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            /// \param angle = Angle to rotate by
            /// \param axis = rotation axis
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 rotate(float angle, const surf::surf_vector3& axis);

            /// rotate matrix by direction normalized vector
            static inline surf_matrix4x4 rotate_z(const surf_vector2 direction);

            static inline surf_vector2 extract_dir(const surf_matrix4x4& matrix);
            static inline surf_vector3 get_dir(const surf_matrix4x4& matrix,const surf_vector3& ortho = surf_vector3(1,0,0));
            static inline surf_matrix4x4& replace_dir(const surf::surf_vector2& direction_xy,surf_matrix4x4& out_matrix);

            static inline surf_matrix4x4 from_pos_dir(const surf::surf_vector3& pos,const surf_vector2 direction);

            static surf_matrix4x4 rotate_z(float angle);
            /// \brief Create a rotation matrix using XYZ euler angles
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            ///
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 rotate(float angle_x, float angle_y, float angle_z, EulerOrder euler);

            /// \brief Create a scale matrix
            ///
            /// \param x = Scale X
            /// \param y = Scale Y
            /// \param z = Scale Z
            /// \return The matrix
            static surf_matrix4x4 scale(float x, float y, float z);

            /// \brief Create a translation matrix
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            /// \param x = Translate X
            /// \param y = Translate Y
            /// \param z = Translate Z
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 translate(float x, float y, float z);
            static surf_matrix4x4 translate(const surf_vector3& v);

            /// \brief Create the "look at" matrix
            ///
            /// Matrix is created in the Column-Major matrix format (opengl native)
            /// \param eye_x = Eye position X
            /// \param eye_y = Eye position Y
            /// \param eye_z = Eye position Z
            /// \param center_x = Center X
            /// \param center_y = Center Y
            /// \param center_z = Center Z
            /// \param up_x = Translation X
            /// \param up_y = Translation Y
            /// \param up_z = Translation Z
            /// \return The matrix (in column-major format)
            static surf_matrix4x4 look_at(
                    float eye_x, float eye_y, float eye_z,
                    float center_x, float center_y, float center_z,
                    float up_x, float up_y, float up_z);
            static surf_matrix4x4 look_at(const surf_vector3& eye,
                                          const surf_vector3& center, const surf_vector3& up);
        
            /// \brief Multiply 2 matrices
            ///
            /// This multiplies the matrix as follows: result = matrix1 * matrix2
            ///
            /// \param matrix_1 = First Matrix to multiply
            /// \param matrix_2 = Second Matrix to multiply
            /// \return The matrix
            static surf_matrix4x4 multiply(const surf_matrix4x4 &matrix_1, const surf_matrix4x4 &matrix_2);

            /// \brief Add 2 matrices
            ///
            /// This adds the matrix as follows: result = matrix1 + matrix2
            ///
            /// \param matrix_1 = First Matrix to add
            /// \param matrix_2 = Second Matrix to add
            /// \return The matrix
            static surf_matrix4x4 add(const surf_matrix4x4 &matrix_1, const surf_matrix4x4 &matrix_2);

            /// \brief Subtract 2 matrices
            ///
            /// This subtracts the matrix as follows: result = matrix1 - matrix2
            ///
            /// \param matrix_1 = First Matrix to subtract
            /// \param matrix_2 = Second Matrix to subtract
            /// \return The matrix
            static surf_matrix4x4 subtract(const surf_matrix4x4 &matrix_1, const surf_matrix4x4 &matrix_2);

            /// \brief Calculate the adjoint (or known as Adjugate or Conjugate Transpose) of a matrix
            ///
            /// \param matrix = The matrix to use
            /// \return The adjoint matrix
            static surf_matrix4x4 adjoint(const surf_matrix4x4 &matrix);

            /// \brief Calculate the matrix inverse of a matrix
            ///
            /// Creates a zero matrix if the determinent == 0
            /// \param matrix = The matrix to use
            /// \return The inversed matrix
            static surf_matrix4x4 inverse(const surf_matrix4x4 &matrix);

            /// \brief Calculate the transpose of a matrix
            ///
            /// \param matrix = The matrix to use
            /// \return The transposed matrix
            static surf_matrix4x4 transpose(const surf_matrix4x4 &matrix);

   
            /// The matrix (in column-major format)
            float matrix[16];

            /// \brief Returns the x coordinate for the point (0,0,0) multiplied with this matrix.
            float get_origin_x() const { return matrix[12]; }

            /// \brief Returns the y coordinate for the point (0,0,0) multiplied with this matrix.
            float get_origin_y() const { return matrix[13]; }

            /// \brief Returns the z coordinate for the point (0,0,0) multiplied with this matrix.
            float get_origin_z() const { return matrix[14]; }

            surf_vector3    get_origin() const {
                return surf_vector3(get_origin_x(),get_origin_y(),get_origin_z());
            }
            /// \brief Extract the euler angles (in radians) from a matrix (in column-major format)
            ///
            /// \return The x,y,z angles (in radians)
            surf_vector3 get_euler(EulerOrder euler) const;

            /// \brief Get a transformed point from the matrix (in column-major format)
            ///
            /// \return The transformed point
            surf_vector3 transform_point(const surf_vector3 &vector) const;

  
            /// \brief Multiply this matrix and a specified matrix.
            ///
            /// This multiplies the matrix as follows: this = mult * this
            ///
            /// \param mult = Matrix to multiply
            ///
            /// \return reference to this object
            surf_matrix4x4 &multiply(const surf_matrix4x4 &mult);

            /// \brief Add this matrix and a specified matrix.
            ///
            /// This adds the matrix as follows: this = mult + this
            ///
            /// \param add_matrix = Matrix to add
            ///
            /// \return reference to this object
            surf_matrix4x4 &add(const surf_matrix4x4 &add_matrix);

            /// \brief Subtract this matrix and a specified matrix.
            ///
            /// This subtracts the matrix as follows: this = mult - this
            ///
            /// \param sub_matrix = Matrix to subtract
            ///
            /// \return reference to this object
            surf_matrix4x4 &subtract(const surf_matrix4x4 &sub_matrix);

            /// \brief Scale this matrix
            ///
            /// This is faster than using: multiply(surf_matrix4x4::scale(x,y,z) )
            ///
            /// \param x = Scale X
            /// \param y = Scale Y
            /// \param z = Scale Z
            ///
            /// \return reference to this object
            surf_matrix4x4 &scale_self(float x, float y, float z);
            surf_matrix4x4 &scale_self(const surf_vector3& v) {
                return scale_self(v.x,v.y,v.z);
            }

            /// \brief Translate this matrix
            ///
            /// Matrix is assumed to be in the Column-Major matrix format (opengl native)\n
            /// This is faster than using: multiply(surf_matrix4x4::translate(x,y,z) )
            ///
            /// \param x = Translate X
            /// \param y = Translate Y
            /// \param z = Translate Z
            ///
            /// \return reference to this object
            surf_matrix4x4 &translate_self(float x, float y, float z);

            surf_matrix4x4 &translate_self(const surf_vector3& v ) {
                return translate_self(v.x,v.y,v.z);
            }

            /// \brief Calculate the matrix determinant of this matrix
            ///
            /// \return The determinant
            double det() const;

            /// \brief Calculate the adjoint (or known as adjugate) of this matrix
            ///
            /// \return reference to this object
            surf_matrix4x4 &adjoint();

            /// \brief Calculate the matrix inverse of this matrix
            ///
            /// Creates a zero matrix if the determinent == 0
            /// \return reference to this object
            surf_matrix4x4 &inverse();

            /// \brief Calculate the transpose of this matrix
            ///
            /// \return reference to this object
            surf_matrix4x4 &transpose();

            surf_matrix4x4 transposed() const;
   
            /// \brief Copy assignment operator.
            surf_matrix4x4 &operator =(const surf_matrix4x4 &copy) {
				for (size_t i=0;i<4*4;i++)
					matrix[i]=copy.matrix[i];
				return *this; 
			}

            /// \brief Multiplication operator.
            surf_matrix4x4 operator *(const surf_matrix4x4 &mult) const {
                surf_matrix4x4 result;
                FAST_Matrix4Mul(this->matrix,mult.matrix,result.matrix);
                return result;
            }
            surf_matrix4x4& operator *=(const surf_matrix4x4 &mult) {
                return multiply(mult);
            }
            surf_matrix4x4 operator *(const float mult) const {
                surf_matrix4x4 result;
                for (size_t i = 0; i < 16; ++i)
                    result.matrix[i] = mult * matrix[i];
                return result;
            }
            surf_matrix4x4& operator *=(const float mult) {
                for (size_t i = 0; i < 16; ++i)
                    matrix[i] *= mult;
                return *this;
            }
        
            /// \brief Equality operator.
            bool operator != (const surf_matrix4x4 &other) const {
                for (size_t i = 0; i < 16; ++i)
                    if (other.matrix[i] != matrix[i])
                        return true;
                return false;
            }

            bool operator == (const surf_matrix4x4 &other) const {
                for (size_t i = 0; i < 16; ++i)
                    if (other.matrix[i] != matrix[i])
                        return false;
                return true;
            }

            /// \brief Addition operator.
            surf_matrix4x4 operator +(const surf_matrix4x4 &add_matrix) const { surf_matrix4x4 result = *this; result.add(add_matrix); return result; }
            surf_matrix4x4& operator +=(const surf_matrix4x4 &add_matrix) {for (size_t i = 0; i < 16; ++i) matrix[i] += add_matrix.matrix[i]; return *this; }

            /// \brief Subtraction operator.
            surf_matrix4x4 operator -(const surf_matrix4x4 &sub_matrix) const { surf_matrix4x4 result = *this; result.subtract(sub_matrix); return result; }

			float get(size_t x,size_t y) const { return matrix[x+y*4];}
			void set(size_t x,size_t y,float val) { matrix[x+y*4]=val;} 
		
		surf_matrix4x4 inverted() const {
			surf_matrix4x4 res = *this;
			res.inverse();
			return res;
		}
		surf_matrix4x4 mul(const surf_matrix4x4& m) const {
			surf_matrix4x4 res = *this;
			res.multiply(m);
			return res;
		}
   private:
    };

    inline surf_matrix4x4 &surf_matrix4x4::multiply(const surf_matrix4x4 &mult)
    {
			surf_matrix4x4 result;
            FAST_Matrix4Mul(this->matrix,mult.matrix,result.matrix);
            *this = result;
            return *this;
    }


    /////////////////////////////////////////////////////////////////////////////
    // surf_matrix4x4 construction:

    inline surf_matrix4x4::surf_matrix4x4(const surf_matrix3x3 &copy)
    {
            matrix[0*4 + 0] = copy.matrix[0*3 + 0];
            matrix[0*4 + 1] = copy.matrix[0*3 + 1];
            matrix[0*4 + 2] = copy.matrix[0*3 + 2];
            matrix[0*4 + 3] = 0;
            matrix[1*4 + 0] = copy.matrix[1*3 + 0];
            matrix[1*4 + 1] = copy.matrix[1*3 + 1];
            matrix[1*4 + 2] = copy.matrix[1*3 + 2];
            matrix[1*4 + 3] = 0;
            matrix[2*4 + 0] = copy.matrix[2*3 + 0];
            matrix[2*4 + 1] = copy.matrix[2*3 + 1];
            matrix[2*4 + 2] = copy.matrix[2*3 + 2];
            matrix[2*4 + 3] = 0;
            matrix[3*4 + 0] = 0;
            matrix[3*4 + 1] = 0;
            matrix[3*4 + 2] = 0;
            matrix[3*4 + 3] = 1;
    }



    inline surf_matrix4x4::surf_matrix4x4(const surf_matrix2x2 &copy)
    {
        matrix[0*4 + 0] = copy.matrix[0*2 + 0];
        matrix[0*4 + 1] = copy.matrix[0*2 + 1];
        matrix[0*4 + 2] = 0;
        matrix[0*4 + 3] = 0;
        matrix[1*4 + 0] = copy.matrix[1*2 + 0];
        matrix[1*4 + 1] = copy.matrix[1*2 + 1];
        matrix[1*4 + 2] = 0;
        matrix[1*4 + 3] = 0;
        matrix[2*4 + 0] = 0;
        matrix[2*4 + 1] = 0;
            matrix[2*4 + 2] = 1;
            matrix[2*4 + 3] = 0;
            matrix[3*4 + 0] = 0;
            matrix[3*4 + 1] = 0;
            matrix[3*4 + 2] = 0;
            matrix[3*4 + 3] = 1;
    }
   
    inline surf_matrix4x4 surf_matrix4x4::frustum(float  left, float  right, float  bottom, float  top, float  z_near, float  z_far)
    {
            surf_matrix4x4 frustum_matrix = null;
            float  a = (right + left) / (right - left);
            float  b = (top + bottom) / (top - bottom);
            float  c = -(z_far + z_near) / (z_far - z_near);
            float  d = -(2 * z_far * z_near) / (z_far - z_near);
            frustum_matrix.matrix[0+0*4] = (float) (2*z_near / (right - left));
            frustum_matrix.matrix[1+1*4] = (float) (2*z_near / (top - bottom));
            frustum_matrix.matrix[0+2*4] = (float) a;
            frustum_matrix.matrix[1+2*4] = (float) b;
            frustum_matrix.matrix[2+2*4] = (float) c;
            frustum_matrix.matrix[2+3*4] = (float) d;
            frustum_matrix.matrix[3+2*4] = (float) -1;
            return frustum_matrix;
    }


    // For floats
    inline surf_matrix4x4 surf_matrix4x4::perspective(
            float field_of_view_y_degrees,
            float aspect,
            float z_near,
            float z_far)
    {
        
        surf_matrix4x4 projection_matrix ;
        float field_of_view_y_rad = field_of_view_y_degrees * float(M_PI / 180.0f);
        float f = 1.0f / std::tan(field_of_view_y_rad / 2.0f);
        
        projection_matrix.matrix[0*4+0] = (f/aspect);
        projection_matrix.matrix[0*4+1] = 0;
        projection_matrix.matrix[0*4+2] = 0;
        projection_matrix.matrix[0*4+3] = 0;
        
        projection_matrix.matrix[1*4+0] = 0;
        projection_matrix.matrix[1*4+1] = f;
        projection_matrix.matrix[1*4+2] = 0;
        projection_matrix.matrix[1*4+3] = 0;
                
        projection_matrix.matrix[2*4+0] = 0;
        projection_matrix.matrix[2*4+1] = 0;
        projection_matrix.matrix[2*4+2] = -((z_far + z_near) / (z_far-z_near));
        projection_matrix.matrix[2*4+3] = -1;
        
        projection_matrix.matrix[3*4+0] = 0;
        projection_matrix.matrix[3*4+1] = 0;
        projection_matrix.matrix[3*4+2] = -((2.0f * z_far * z_near) / (z_far - z_near));
        projection_matrix.matrix[3*4+3] = 0;
        return projection_matrix;
        
        /*
        surf::surf_matrix4x4 m;
        float ymax = z_near * tanf(field_of_view_y_degrees * M_PI / 360.0);
        float xmax = ymax * aspect;
        float left = -xmax;
        float right = xmax;
        float bottom = -ymax;
        float top = ymax;
        float temp = 2.0 * z_near;
        float temp2 = right - z_near;
        float temp3 = top - bottom;
        float temp4 = z_far - z_near;
        m.matrix[0] = temp / temp2;
        m.matrix[1] = 0.0;
        m.matrix[2] = 0.0;
        m.matrix[3] = 0.0;
        m.matrix[4] = 0.0;
        m.matrix[5] = temp / temp3;
        m.matrix[6] = 0.0;
        m.matrix[7] = 0.0;
        m.matrix[8] = (right + left) / temp2;
        m.matrix[9] = (top + bottom) / temp3;
        m.matrix[10] = (-z_far - z_near) / temp4;
        m.matrix[11] = -1.0;
        m.matrix[12] = 0.0;
        m.matrix[13] = 0.0;
        m.matrix[14] = (-temp * z_far) / temp4;
        m.matrix[15] = 0.0;
        return m;
         */
    }

    inline surf_matrix4x4 surf_matrix4x4::ortho(float left, float right, float bottom, float top, float z_near, float z_far)
    {
            surf_matrix4x4 ortho_matrix = null;
            float tx = -(right + left) / (right - left);
            float ty = -(top + bottom) / (top - bottom);
            float tz = -(z_far + z_near) / (z_far - z_near);
            ortho_matrix.matrix[0+0*4] = (float) (2 / (right - left));
            ortho_matrix.matrix[1+1*4] = (float) (2 / (top - bottom));
            ortho_matrix.matrix[2+2*4] = (float) (-2 / (z_far - z_near));
            ortho_matrix.matrix[0+3*4] = (float) tx;
            ortho_matrix.matrix[1+3*4] = (float) ty;
            ortho_matrix.matrix[2+3*4] = (float) tz;
            ortho_matrix.matrix[3+3*4] = (float) 1;
            return ortho_matrix;
    }

    inline surf_matrix4x4 surf_matrix4x4::ortho_2d(float left, float right, float bottom, float top)
    {
            return ortho(left, right, bottom, top, (float)-1.0, (float)1.0);
    }
        
    inline surf_matrix4x4 surf_matrix4x4::rotate_z(float angle) {
        surf_matrix4x4 rotate_matrix = identity;
        float c = cosf(angle);
        float s = sinf(angle);
        /* rotate only around z-axis */
        rotate_matrix.matrix[0+0*4] = c;
        rotate_matrix.matrix[1+1*4] = c;
        rotate_matrix.matrix[0+1*4] = -s;
        rotate_matrix.matrix[1+0*4] = s;
        return rotate_matrix;
    }

    inline surf_matrix4x4 surf_matrix4x4::rotate_z(const surf_vector2 direction)
    {
        surf_matrix4x4 rotate_matrix = identity;
        float c = direction.x;
        float s = direction.y;

        rotate_matrix.matrix[0+0*4] =  c ;
        rotate_matrix.matrix[1+1*4] =  c ;
        rotate_matrix.matrix[0+1*4] = -s ;
        rotate_matrix.matrix[1+0*4] =  s ;
        return rotate_matrix;
    }
    inline surf_vector3 surf_matrix4x4::get_dir(const surf_matrix4x4& matrix,const surf_vector3& ortho)
    {
        return matrix.transform_point(ortho) - matrix.transform_point(surf_vector3());
    }
    inline surf_vector2 surf_matrix4x4::extract_dir(const surf_matrix4x4& matrix){
        return surf_vector2(matrix.matrix[0+0*4],matrix.matrix[1+0*4]);
    }
    inline surf_matrix4x4& surf_matrix4x4::replace_dir(const surf::surf_vector2& direction_xy,surf_matrix4x4& out_matrix){
        surf::surf_vector2 dir = direction_xy.normalized();

        float c = dir.x;
        float s = dir.y;
        /* rotate only around z-axis */
        out_matrix.matrix[0+0*4] =  c ;
        out_matrix.matrix[1+1*4] =  c ;
        out_matrix.matrix[0+1*4] = -s ;
        out_matrix.matrix[1+0*4] =  s ;
        return out_matrix;
    }

    inline surf_matrix4x4 surf_matrix4x4::from_pos_dir(const surf_vector3& pos,const surf_vector2 direction_xy)
    {
        surf_matrix4x4 return_matrix = identity;
        return_matrix.matrix[0+3*4] = pos.x;
        return_matrix.matrix[1+3*4] = pos.y;
        return_matrix.matrix[2+3*4] = pos.z;

        surf::surf_vector2 dir = direction_xy.normalized();

        float c = dir.x;
        float s = dir.y;

        /* rotate only around z-axis */
        return_matrix.matrix[0+0*4] =  c ;
        return_matrix.matrix[1+1*4] =  c ;
        return_matrix.matrix[0+1*4] = -s ;
        return_matrix.matrix[1+0*4] =  s ;
        return return_matrix;
    }

    inline surf_matrix4x4 surf_matrix4x4::rotate(float angle, float x, float y, float z, bool normalize)
    {
        surf_matrix4x4 rotate_matrix = identity;
        float c = cosf(angle);
        float s = sinf(angle);

        if (x == 0.0f) {
              if (y == 0.0f) {
                 if (z != 0.0f) {
                    /* rotate only around z-axis */
                    rotate_matrix.matrix[0+0*4] = c;
                    rotate_matrix.matrix[1+1*4] = c;
                    if (z < 0.0F) {
                       rotate_matrix.matrix[0+1*4] = s;
                       rotate_matrix.matrix[1+0*4] = -s;
                    }
                    else {
                       rotate_matrix.matrix[0+1*4] = -s;
                       rotate_matrix.matrix[1+0*4] = s;
                    }
                    return rotate_matrix;
                 }
              }
              else if (z == 0.0F) {
                 /* rotate only around y-axis */
                 rotate_matrix.matrix[0+0*4] = c;
                 rotate_matrix.matrix[2+2*4] = c;
                 if (y < 0.0F) {
                    rotate_matrix.matrix[0+2*4] = -s;
                    rotate_matrix.matrix[2+0*4] = s;
                 }
                 else {
                    rotate_matrix.matrix[0+2*4] = s;
                    rotate_matrix.matrix[2+0*4] = -s;
                 }
                 return rotate_matrix;
              }
           }
           else if (y == 0.0F) {
              if (z == 0.0F) {
                 /* rotate only around x-axis */
                 rotate_matrix.matrix[1+1*4] = c;
                 rotate_matrix.matrix[2+2*4] = c;
                 if (x < 0.0F) {
                    rotate_matrix.matrix[1+2*4] = s;
                    rotate_matrix.matrix[2+1*4] = -s;
                 }
                 else {
                    rotate_matrix.matrix[1+2*4] = -s;
                    rotate_matrix.matrix[2+1*4] = s;
                 }
                 return rotate_matrix;
              }
           }

            if (normalize)
            {
                    float len2 = x*x+y*y+z*z;
                    if (len2 != (float)1)
                    {
						float length = std::sqrt(len2);
                            if (length > (float) 0)
                            {
                                    x /= length;
                                    y /= length;
                                    z /= length;
                            }
                            else
                            {
                                    x = (float) 0;
                                    y = (float) 0;
                                    z = (float) 0;
                            }
                    }
            }



            float c_one = 1.0f - c;
            float xx = x * x;
            float xy = x * y;
            float xz = x * z;
            float yy = y * y;
            float yz = y * z;
            float zz = z * z;

            float xs = x * s;
            float ys = y * s;
            float zs = z * s;

            rotate_matrix.matrix[0+0*4] = c_one*xx + c;
            rotate_matrix.matrix[0+1*4] = c_one*xy - zs;
            rotate_matrix.matrix[0+2*4] = c_one*xz + ys;

            rotate_matrix.matrix[1+0*4] = c_one*xy + zs;
            rotate_matrix.matrix[1+1*4] = c_one*yy + c;
            rotate_matrix.matrix[1+2*4] = c_one*yz - xs;

            rotate_matrix.matrix[2+0*4] = c_one*xz - ys;
            rotate_matrix.matrix[2+1*4] = c_one*yz + xs;
            rotate_matrix.matrix[2+2*4] = c_one*zz + c;

            rotate_matrix.matrix[3+3*4] = 1;
            return rotate_matrix;
    }

    inline surf_matrix4x4 surf_matrix4x4::rotate(float angle, const surf::surf_vector3& axis) {
        return rotate(angle, axis.x, axis.y, axis.z, false);
    }

    inline surf_matrix4x4 surf_matrix4x4::rotate(float angle_x, float angle_y, float angle_z, EulerOrder order)
    {
            surf_matrix4x4 rotation_matrix_x = surf_matrix4x4::rotate(angle_x, 1.0f, 0.0f, 0.0f, false);
            surf_matrix4x4 rotation_matrix_y = surf_matrix4x4::rotate(angle_y, 0.0f, 1.0f, 0.0f, false);
            surf_matrix4x4 rotation_matrix_z = surf_matrix4x4::rotate(angle_z, 0.0f, 0.0f, 1.0f, false);

            switch (order)
            {
                    case EULER_ORDER_XYZ:
                            return rotation_matrix_x * rotation_matrix_y * rotation_matrix_z;
                    case EULER_ORDER_XZY:
                            return rotation_matrix_x * rotation_matrix_z * rotation_matrix_y;
                    case EULER_ORDER_YZX:
                            return rotation_matrix_y * rotation_matrix_z * rotation_matrix_x;
                    case EULER_ORDER_YXZ:
                            return rotation_matrix_y * rotation_matrix_x * rotation_matrix_z;
                    case EULER_ORDER_ZXY:
                            return rotation_matrix_z * rotation_matrix_x * rotation_matrix_y;
                    case EULER_ORDER_ZYX:
                            return rotation_matrix_z * rotation_matrix_y * rotation_matrix_x;
                    default:
                            sstl_assert( false && "Unknown euler order");
            }
            return surf_matrix4x4();

    }

    inline surf_vector3 surf_matrix4x4::get_euler(EulerOrder order) const
    {
            surf_vector3 angles;

            int pos_i;
            int pos_j;
            int pos_k;

            // Obtain the correct xyz rotation position from the original rotation order
            switch (order)
            {
                    case EULER_ORDER_XYZ:
                            pos_i = 0; pos_j = 1; pos_k = 2; break;
                    case EULER_ORDER_XZY:
                            pos_i = 0; pos_j = 2; pos_k = 1; break;
                    case EULER_ORDER_YZX:
                            pos_i = 2; pos_j = 0; pos_k = 1; break;
                    case EULER_ORDER_YXZ:
                            pos_i = 1; pos_j = 0; pos_k = 2; break;
                    case EULER_ORDER_ZXY:
                            pos_i = 1; pos_j = 2; pos_k = 0; break;
                    case EULER_ORDER_ZYX:
                            pos_i = 2; pos_j = 1; pos_k = 0; break;
                    default:
                            sstl_assert(false && "Unknown euler order");
            }

            float cy = float(sqrt(matrix[ (4*pos_i) + pos_i ]*matrix[ (4*pos_i) + pos_i ] + matrix[ (4*pos_j) + pos_i ]*matrix[ (4*pos_j) + pos_i ]));
            if (cy > (float) 16.0*FLT_EPSILON)
            {
				angles.x = std::atan2(matrix[ (4*pos_k) + pos_j ], matrix[ (4*pos_k) + pos_k ]);
                    angles.y = std::atan2(-matrix[ (4*pos_k) + pos_i ], cy);
                    angles.z = std::atan2(matrix[ (4*pos_j) + pos_i ], matrix[ (4*pos_i) + pos_i ]);
            }
            else
            {
                    angles.x = std::atan2(-matrix[ (4*pos_j) + pos_k ], matrix[ (4*pos_j) + pos_j ]);
                    angles.y = std::atan2(-matrix[ (4*pos_k) + pos_i ], cy);
                    angles.z = 0;
            }

            // Swap the xyz value to the specified euler angle
            switch (order)
            {
                    case EULER_ORDER_XYZ:
                            break;
                    case EULER_ORDER_XZY:
                            angles = surf_vector3(angles.x, angles.z, angles.y);
                            break;
                    case EULER_ORDER_YZX:
                            angles = surf_vector3(angles.y, angles.z, angles.x);
                            break;
                    case EULER_ORDER_YXZ:
                            angles = surf_vector3(angles.y, angles.x, angles.z);
                            break;
                    case EULER_ORDER_ZXY:
                            angles = surf_vector3(angles.z, angles.x, angles.y);
                            break;
                    case EULER_ORDER_ZYX:
                            angles = surf_vector3(angles.z, angles.y, angles.x);
                            break;
            }

            return angles;
    }

    inline surf_vector3 surf_matrix4x4::transform_point(const surf_vector3 &vector) const
    {
        return FAST_Matrix4TransformVector3(matrix,vector);
    }

    inline surf_matrix4x4 surf_matrix4x4::scale(float x, float y, float z)
    {
            surf_matrix4x4 scale_matrix = null;
            scale_matrix.matrix[0+0*4] = x;
            scale_matrix.matrix[1+1*4] = y;
            scale_matrix.matrix[2+2*4] = z;
            scale_matrix.matrix[3+3*4] = 1;
            return scale_matrix;
    }

    inline surf_matrix4x4 surf_matrix4x4::translate(float x, float y, float z)
    {
            surf_matrix4x4 translate_matrix = identity;
            translate_matrix.matrix[0+3*4] = x;
            translate_matrix.matrix[1+3*4] = y;
            translate_matrix.matrix[2+3*4] = z;
            return translate_matrix;
    }

    inline surf_matrix4x4 surf_matrix4x4::translate(const surf_vector3& v)
    {
        return translate(v.x, v.y, v.z);
    }



    // For floats
    inline surf_matrix4x4 surf_matrix4x4::look_at(
            float eye_x, float eye_y, float eye_z,
            float center_x, float center_y, float center_z,
            float up_x, float up_y, float up_z)
    {
            float f[3] = { center_x - eye_x, center_y - eye_y, center_z - eye_z };
            float length_f = std::sqrt(f[0]*f[0] + f[1]*f[1] + f[2]*f[2]);
            f[0] /= length_f;
            f[1] /= length_f;
            f[2] /= length_f;

            float up[3] = { up_x, up_y, up_z };
            float length_up = std::sqrt(up[0]*up[0] + up[1]*up[1] + up[2]*up[2]);
            up[0] /= length_up;
            up[1] /= length_up;
            up[2] /= length_up;

            surf_vector4 fv = surf_vector4(f[0], f[1], f[2],0.0f);
            surf_vector4 s = surf_vector4::cross3(fv, surf_vector4(up[0], up[1], up[2],0.0f));
            surf_vector4 u = surf_vector4::cross3(s, fv);

            surf_matrix4x4 m = identity;
            m.matrix[0+0*4] =  s.x;
            m.matrix[0+1*4] =  s.y;
            m.matrix[0+2*4] =  s.z;
            m.matrix[1+0*4] =  u.x;
            m.matrix[1+1*4] =  u.y;
            m.matrix[1+2*4] =  u.z;
            m.matrix[2+0*4] =  -f[0];
            m.matrix[2+1*4] =  -f[1];
            m.matrix[2+2*4] =  -f[2];
            m.matrix[3+3*4] = 1;
            //m.multiply();
            return m * translate( -eye_x,  -eye_y,  -eye_z) ;
    }

    inline surf_matrix4x4 surf_matrix4x4::look_at(const surf_vector3& eye,
                                                  const surf_vector3& center,
                                                  const surf_vector3& up)
    {
        return look_at(eye.x, eye.y, eye.z,
                       center.x, center.y, center.z,
                       up.x, up.y, up.z);
    }

    inline surf_matrix4x4 surf_matrix4x4::multiply(const surf_matrix4x4 &matrix_1, const surf_matrix4x4 &matrix_2)
    {
            surf_matrix4x4 dest;
            FAST_Matrix4Mul(matrix_1.matrix, matrix_2.matrix, dest.matrix);
            return dest;
    }

    inline surf_matrix4x4 surf_matrix4x4::add(const surf_matrix4x4 &matrix_1, const surf_matrix4x4 &matrix_2)
    {
            surf_matrix4x4 dest(matrix_2);
            dest.add(matrix_1);
            return dest;
    }

    inline surf_matrix4x4 surf_matrix4x4::subtract(const surf_matrix4x4 &matrix_1, const surf_matrix4x4 &matrix_2)
    {
            surf_matrix4x4 dest(matrix_2);
            dest.subtract(matrix_1);
            return dest;
    }
    inline surf_matrix4x4 surf_matrix4x4::adjoint(const surf_matrix4x4 &matrix)
    {
            surf_matrix4x4 dest(matrix);
            dest.adjoint();
            return dest;
    }

    inline surf_matrix4x4 surf_matrix4x4::inverse(const surf_matrix4x4 &matrix)
    {
            surf_matrix4x4 dest(matrix);
            dest.inverse();
            return dest;
    }

    inline surf_matrix4x4 surf_matrix4x4::transpose(const surf_matrix4x4 &matrix)
    {
            surf_matrix4x4 dest(matrix);
            dest.transpose();
            return dest;
    }

    /////////////////////////////////////////////////////////////////////////////
    // surf_matrix4x4 attributes:

    /////////////////////////////////////////////////////////////////////////////
    // surf_matrix4x4 operators:



    /////////////////////////////////////////////////////////////////////////////
    // surf_matrix4x4 operations:


    inline surf_matrix4x4 &surf_matrix4x4::scale_self(float x, float y, float z)
    {
            matrix[0+4*0] *= x;
            matrix[0+4*1] *= y;
            matrix[0+4*2] *= z;

            matrix[1+4*0] *= x;
            matrix[1+4*1] *= y;
            matrix[1+4*2] *= z;

            matrix[2+4*0] *= x;
            matrix[2+4*1] *= y;
            matrix[2+4*2] *= z;

            matrix[3+4*0] *= x;
            matrix[3+4*1] *= y;
            matrix[3+4*2] *= z;
            return *this;
    }

    inline surf_matrix4x4 &surf_matrix4x4::translate_self(float x, float y, float z)
    {
            float translate_value_1 = (matrix[0+4*0] * x) + (matrix[0+4*1] * y) + (matrix[0+4*2] * z) + matrix[0+4*3];
            float translate_value_2 = (matrix[1+4*0] * x) + (matrix[1+4*1] * y) + (matrix[1+4*2] * z) + matrix[1+4*3];
            float translate_value_3 = (matrix[2+4*0] * x) + (matrix[2+4*1] * y) + (matrix[2+4*2] * z) + matrix[2+4*3];
            float translate_value_4 = (matrix[3+4*0] * x) + (matrix[3+4*1] * y) + (matrix[3+4*2] * z) + matrix[3+4*3];

            matrix[0+4*3] = translate_value_1;
            matrix[1+4*3] = translate_value_2;
            matrix[2+4*3] = translate_value_3;
            matrix[3+4*3] = translate_value_4;
            return *this;
    }


    inline surf_matrix4x4 &surf_matrix4x4::add(const surf_matrix4x4 &add_matrix)
    {
            matrix[(0*4) + 0] += add_matrix.matrix[(0*4) + 0];
            matrix[(0*4) + 1] += add_matrix.matrix[(0*4) + 1];
            matrix[(0*4) + 2] += add_matrix.matrix[(0*4) + 2];
            matrix[(0*4) + 3] += add_matrix.matrix[(0*4) + 3];
            matrix[(1*4) + 0] += add_matrix.matrix[(1*4) + 0];
            matrix[(1*4) + 1] += add_matrix.matrix[(1*4) + 1];
            matrix[(1*4) + 2] += add_matrix.matrix[(1*4) + 2];
            matrix[(1*4) + 3] += add_matrix.matrix[(1*4) + 3];
            matrix[(2*4) + 0] += add_matrix.matrix[(2*4) + 0];
            matrix[(2*4) + 1] += add_matrix.matrix[(2*4) + 1];
            matrix[(2*4) + 2] += add_matrix.matrix[(2*4) + 2];
            matrix[(2*4) + 3] += add_matrix.matrix[(2*4) + 3];
            matrix[(3*4) + 0] += add_matrix.matrix[(3*4) + 0];
            matrix[(3*4) + 1] += add_matrix.matrix[(3*4) + 1];
            matrix[(3*4) + 2] += add_matrix.matrix[(3*4) + 2];
            matrix[(3*4) + 3] += add_matrix.matrix[(3*4) + 3];
            return *this;
    }

    inline surf_matrix4x4 &surf_matrix4x4::subtract(const surf_matrix4x4 &sub_matrix)
    {
            matrix[(0*4) + 0] = sub_matrix.matrix[(0*4) + 0] - matrix[(0*4) + 0];
            matrix[(0*4) + 1] = sub_matrix.matrix[(0*4) + 1] - matrix[(0*4) + 1];
            matrix[(0*4) + 2] = sub_matrix.matrix[(0*4) + 2] - matrix[(0*4) + 2];
            matrix[(0*4) + 3] = sub_matrix.matrix[(0*4) + 3] - matrix[(0*4) + 3];
            matrix[(1*4) + 0] = sub_matrix.matrix[(1*4) + 0] - matrix[(1*4) + 0];
            matrix[(1*4) + 1] = sub_matrix.matrix[(1*4) + 1] - matrix[(1*4) + 1];
            matrix[(1*4) + 2] = sub_matrix.matrix[(1*4) + 2] - matrix[(1*4) + 2];
            matrix[(1*4) + 3] = sub_matrix.matrix[(1*4) + 3] - matrix[(1*4) + 3];
            matrix[(2*4) + 0] = sub_matrix.matrix[(2*4) + 0] - matrix[(2*4) + 0];
            matrix[(2*4) + 1] = sub_matrix.matrix[(2*4) + 1] - matrix[(2*4) + 1];
            matrix[(2*4) + 2] = sub_matrix.matrix[(2*4) + 2] - matrix[(2*4) + 2];
            matrix[(2*4) + 3] = sub_matrix.matrix[(2*4) + 3] - matrix[(2*4) + 3];
            matrix[(3*4) + 0] = sub_matrix.matrix[(3*4) + 0] - matrix[(3*4) + 0];
            matrix[(3*4) + 1] = sub_matrix.matrix[(3*4) + 1] - matrix[(3*4) + 1];
            matrix[(3*4) + 2] = sub_matrix.matrix[(3*4) + 2] - matrix[(3*4) + 2];
            matrix[(3*4) + 3] = sub_matrix.matrix[(3*4) + 3] - matrix[(3*4) + 3];
            return *this;
    }

    inline double surf_matrix4x4::det() const
    {
            surf_matrix3x3 temp_matrix;
            float a, b, c, d;
            float value;

            temp_matrix = surf_matrix3x3(
                    matrix[1 * 4 + 1], matrix[2 * 4 + 1], matrix[3 * 4 + 1],
                    matrix[1 * 4 + 2], matrix[2 * 4 + 2], matrix[3 * 4 + 2],
                    matrix[1 * 4 + 3], matrix[2 * 4 + 3], matrix[3 * 4 + 3]);
            a = (float)temp_matrix.det();

            temp_matrix = surf_matrix3x3(
                    matrix[1 * 4 + 0], matrix[2 * 4 + 0], matrix[3 * 4 + 0],
                    matrix[1 * 4 + 2], matrix[2 * 4 + 2], matrix[3 * 4 + 2],
                    matrix[1 * 4 + 3], matrix[2 * 4 + 3], matrix[3 * 4 + 3]);
            b = (float)temp_matrix.det();

            temp_matrix = surf_matrix3x3(
                    matrix[1 * 4 + 0], matrix[2 * 4 + 0], matrix[3 * 4 + 0],
                    matrix[1 * 4 + 1], matrix[2 * 4 + 1], matrix[3 * 4 + 1],
                    matrix[1 * 4 + 3], matrix[2 * 4 + 3], matrix[3 * 4 + 3]);
            c = (float)temp_matrix.det();

            temp_matrix = surf_matrix3x3(
                    matrix[1 * 4 + 0], matrix[2 * 4 + 0], matrix[3 * 4 + 0],
                    matrix[1 * 4 + 1], matrix[2 * 4 + 1], matrix[3 * 4 + 1],
                    matrix[1 * 4 + 2], matrix[2 * 4 + 2], matrix[3 * 4 + 2]);
            d = (float)temp_matrix.det();

            value  = matrix[0 * 4 + 0] * a;
            value -= matrix[0 * 4 + 1] * b;
            value += matrix[0 * 4 + 2] * c;
            value -= matrix[0 * 4 + 3] * d;

            return value;
    }

    inline surf_matrix4x4 &surf_matrix4x4::adjoint()
    {
            surf_matrix4x4 result;
            surf_matrix3x3 m;

            m = surf_matrix3x3(
                            matrix[1*4 + 1], matrix[2*4 + 1], matrix[3*4 + 1],
                            matrix[1*4 + 2], matrix[2*4 + 2], matrix[3*4 + 2],
                            matrix[1*4 + 3], matrix[2*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 0 * 4 + 0 ] = (float) m.det();

            m = surf_matrix3x3(
                            matrix[1*4 + 0], matrix[2*4 + 0], matrix[3*4 + 0],
                            matrix[1*4 + 2], matrix[2*4 + 2], matrix[3*4 + 2],
                            matrix[1*4 + 3], matrix[2*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 1 * 4 + 0 ] = (float) -m.det();

            m = surf_matrix3x3(
                            matrix[1*4 + 0], matrix[2*4 + 0], matrix[3*4 + 0],
                            matrix[1*4 + 1], matrix[2*4 + 1], matrix[3*4 + 1],
                            matrix[1*4 + 3], matrix[2*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 2 * 4 + 0 ] = (float)  m.det();

            m = surf_matrix3x3(
                            matrix[1*4 + 0], matrix[2*4 + 0], matrix[3*4 + 0],
                            matrix[1*4 + 1], matrix[2*4 + 1], matrix[3*4 + 1],
                            matrix[1*4 + 2], matrix[2*4 + 2], matrix[3*4 + 2] );
            result.matrix[ 3 * 4 + 0 ] = (float) -m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 1], matrix[2*4 + 1], matrix[3*4 + 1],
                            matrix[0*4 + 2], matrix[2*4 + 2], matrix[3*4 + 2],
                            matrix[0*4 + 3], matrix[2*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 0 * 4 + 1 ] = (float) -m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[2*4 + 0], matrix[3*4 + 0],
                            matrix[0*4 + 2], matrix[2*4 + 2], matrix[3*4 + 2],
                            matrix[0*4 + 3], matrix[2*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 1 * 4 + 1 ] = (float)  m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[2*4 + 0], matrix[3*4 + 0],
                            matrix[0*4 + 1], matrix[2*4 + 1], matrix[3*4 + 1],
                            matrix[0*4 + 3], matrix[2*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 2 * 4 + 1 ] = (float) -m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[2*4 + 0], matrix[3*4 + 0],
                            matrix[0*4 + 1], matrix[2*4 + 1], matrix[3*4 + 1],
                            matrix[0*4 + 2], matrix[2*4 + 2], matrix[3*4 + 2] );
            result.matrix[ 3 * 4 + 1 ] = (float)  m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 1], matrix[1*4 + 1], matrix[3*4 + 1],
                            matrix[0*4 + 2], matrix[1*4 + 2], matrix[3*4 + 2],
                            matrix[0*4 + 3], matrix[1*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 0 * 4 + 2 ] = (float)  m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[1*4 + 0], matrix[3*4 + 0],
                            matrix[0*4 + 2], matrix[1*4 + 2], matrix[3*4 + 2],
                            matrix[0*4 + 3], matrix[1*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 1 * 4 + 2 ] = (float) -m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[1*4 + 0], matrix[3*4 + 0],
                            matrix[0*4 + 1], matrix[1*4 + 1], matrix[3*4 + 1],
                            matrix[0*4 + 3], matrix[1*4 + 3], matrix[3*4 + 3] );
            result.matrix[ 2 * 4 + 2 ] = (float)  m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[1*4 + 0], matrix[3*4 + 0],
                            matrix[0*4 + 1], matrix[1*4 + 1], matrix[3*4 + 1],
                            matrix[0*4 + 2], matrix[1*4 + 2], matrix[3*4 + 2] );
            result.matrix[ 3 * 4 + 2 ] = (float) -m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 1], matrix[1*4 + 1], matrix[2*4 + 1],
                            matrix[0*4 + 2], matrix[1*4 + 2], matrix[2*4 + 2],
                            matrix[0*4 + 3], matrix[1*4 + 3], matrix[2*4 + 3] );
            result.matrix[ 0 * 4 + 3 ] = (float) -m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[1*4 + 0], matrix[2*4 + 0],
                            matrix[0*4 + 2], matrix[1*4 + 2], matrix[2*4 + 2],
                            matrix[0*4 + 3], matrix[1*4 + 3], matrix[2*4 + 3] );
            result.matrix[ 1 * 4 + 3 ] = (float)  m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[1*4 + 0], matrix[2*4 + 0],
                            matrix[0*4 + 1], matrix[1*4 + 1], matrix[2*4 + 1],
                            matrix[0*4 + 3], matrix[1*4 + 3], matrix[2*4 + 3] );
            result.matrix[ 2 * 4 + 3 ] = (float) -m.det();

            m = surf_matrix3x3(
                            matrix[0*4 + 0], matrix[1*4 + 0], matrix[2*4 + 0],
                            matrix[0*4 + 1], matrix[1*4 + 1], matrix[2*4 + 1],
                            matrix[0*4 + 2], matrix[1*4 + 2], matrix[2*4 + 2] );
            result.matrix[ 3 * 4 + 3 ] = (float)  m.det();

            *this = result;
            return *this;
    }

    inline surf_matrix4x4 &surf_matrix4x4::inverse()
    {
            double d;

            d = det();

            // Inverse unknown when determinant is close to zero
            if (fabs(d) < 1e-15)
            {
                    *this = null;
            }
            else
            {
                    surf_matrix4x4 result = *this;
                    result.adjoint();

                    d=1.0/d;	// Inverse the determinant
                    for (int i=0; i<16; i++)
                    {
                            result.matrix[i] = (float) (result.matrix[i] * d);
                    }

                    *this = result;
            }
            return *this;
    }

    inline surf_matrix4x4 &surf_matrix4x4::transpose()
    {
            float original[16];
            for (int cnt=0; cnt<16; cnt++)
                    original[cnt] = matrix[cnt];

            matrix[0*4+0] = original[0*4+0];
            matrix[0*4+1] = original[1*4+0];
            matrix[0*4+2] = original[2*4+0];
            matrix[0*4+3] = original[3*4+0];
        
            matrix[1*4+0] = original[0*4+1];
            matrix[1*4+1] = original[1*4+1];
            matrix[1*4+2] = original[2*4+1];
            matrix[1*4+3] = original[3*4+1];
        
            matrix[2*4+0] = original[0*4+2];
            matrix[2*4+1] = original[1*4+2];
            matrix[2*4+2] = original[2*4+2];
            matrix[2*4+3] = original[3*4+2];
        
            matrix[3*4+0] = original[0*4+3];
            matrix[3*4+1] = original[1*4+3];
            matrix[3*4+2] = original[2*4+3];
            matrix[3*4+3] = original[3*4+3];
        

            return *this;
    }

    inline surf_matrix4x4 surf_matrix4x4::transposed() const {
        surf_matrix4x4 res;
        res.matrix[0*4+0] = matrix[0*4+0];
        res.matrix[0*4+1] = matrix[1*4+0];
        res.matrix[0*4+2] = matrix[2*4+0];
        res.matrix[0*4+3] = matrix[3*4+0];
        
        res.matrix[1*4+0] = matrix[0*4+1];
        res.matrix[1*4+1] = matrix[1*4+1];
        res.matrix[1*4+2] = matrix[2*4+1];
        res.matrix[1*4+3] = matrix[3*4+1];
        
        res.matrix[2*4+0] = matrix[0*4+2];
        res.matrix[2*4+1] = matrix[1*4+2];
        res.matrix[2*4+2] = matrix[2*4+2];
        res.matrix[2*4+3] = matrix[3*4+2];
        
        res.matrix[3*4+0] = matrix[0*4+3];
        res.matrix[3*4+1] = matrix[1*4+3];
        res.matrix[3*4+2] = matrix[2*4+3];
        res.matrix[3*4+3] = matrix[3*4+3];
        return res;
    }

    /////////////////////////////////////////////////////////////////////////////
    // surf_matrix4x4 implementation:





    inline surf_matrix3x3::surf_matrix3x3(const surf_matrix4x4 &copy)
    {
            matrix[0*3 + 0] = copy.matrix[0*4 + 0];
            matrix[0*3 + 1] = copy.matrix[0*4 + 1];
            matrix[0*3 + 2] = copy.matrix[0*4 + 2];
            matrix[1*3 + 0] = copy.matrix[1*4 + 0];
            matrix[1*3 + 1] = copy.matrix[1*4 + 1];
            matrix[1*3 + 2] = copy.matrix[1*4 + 2];
            matrix[2*3 + 0] = copy.matrix[2*4 + 0];
            matrix[2*3 + 1] = copy.matrix[2*4 + 1];
            matrix[2*3 + 2] = copy.matrix[2*4 + 2];
    }

    inline surf_matrix3x3 &surf_matrix3x3::operator =(const surf_matrix4x4 &copy)
    {
            matrix[0*3 + 0] = copy.matrix[0*4 + 0];
            matrix[0*3 + 1] = copy.matrix[0*4 + 1];
            matrix[0*3 + 2] = copy.matrix[0*4 + 2];
            matrix[1*3 + 0] = copy.matrix[1*4 + 0];
            matrix[1*3 + 1] = copy.matrix[1*4 + 1];
            matrix[1*3 + 2] = copy.matrix[1*4 + 2];
            matrix[2*3 + 0] = copy.matrix[2*4 + 0];
            matrix[2*3 + 1] = copy.matrix[2*4 + 1];
            matrix[2*3 + 2] = copy.matrix[2*4 + 2];
            return *this;
    }




    inline surf_vector4 operator * (const surf_vector4& v, const surf_matrix4x4& m)
    {
            return surf_vector4(
                    m.matrix[0*4+0]*v.x + m.matrix[0*4+1]*v.y + m.matrix[0*4+2]*v.z + m.matrix[0*4+3]*v.w,
                    m.matrix[1*4+0]*v.x + m.matrix[1*4+1]*v.y + m.matrix[1*4+2]*v.z + m.matrix[1*4+3]*v.w,
                    m.matrix[2*4+0]*v.x + m.matrix[2*4+1]*v.y + m.matrix[2*4+2]*v.z + m.matrix[2*4+3]*v.w,
                    m.matrix[3*4+0]*v.x + m.matrix[3*4+1]*v.y + m.matrix[3*4+2]*v.z + m.matrix[3*4+3]*v.w);
    }

    inline surf_vector4 operator * (const surf_matrix4x4& m, const surf_vector4& v)
    {
        surf_vector4 res;
        FAST_Matrix4MulVector4(m.matrix, &v.x, &res.x);
        return res;
    }

    inline std::ostream &operator <<(std::ostream& o, const surf_matrix4x4& m)
    {
        return o << "{ "
                 << "{" << m.matrix[0 * 4] << ", " << m.matrix[0 * 4 + 1] << ", " << m.matrix[0 * 4 + 2] << "}, "
                 << "{" << m.matrix[1 * 4] << ", " << m.matrix[1 * 4 + 1] << ", " << m.matrix[1 * 4 + 2] << "}, "
                 << "{" << m.matrix[2 * 4] << ", " << m.matrix[2 * 4 + 1] << ", " << m.matrix[2 * 4 + 2] << "}, "
                 << "{" << m.matrix[3 * 4] << ", " << m.matrix[3 * 4 + 1] << ", " << m.matrix[3 * 4 + 2] << "} }";
    }

END_NAMESPACE_SURF

#endif /*SURF_MATRIX4_H_INCLUDED*/
