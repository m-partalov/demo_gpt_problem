/*
 *  sb_surf_transform.h
 *  SR
 *
 *  Created by Андрей Куницын on 07.02.11.
 *  Copyright 2011 andryblack. All rights reserved.
 *
 */

#ifndef SURF_TRANSFORM2D_H_INCLUDED
#define SURF_TRANSFORM2D_H_INCLUDED

#include "surf_math.h"
#include "surf_matrix2.h"

NAMESPACE_SURF
	
    struct surf_transform {
    private:
        surf_matrix2x2    m;
        bool    complex;
    public:
        surf_point    v;
        
        surf_transform()  : m(surf_matrix2x2::identity()),complex(false),v(0.0f,0.0f) {}
        surf_transform(const surf_transform& other)  : m(other.m),complex(other.complex),v(other.v){
        }
        surf_transform& operator = (const surf_transform& other)  {
            m = other.m;
            v = other.v;
            complex = other.complex;
            return *this;
        }
        void reset() {
            m = surf_matrix2x2::identity();
            v = surf_point(0.0,0.0);
            complex = false;
        }
        
        void multiply(const surf_matrix2x2 &_m)
        {
            m *= _m;
            complex = true;
        }
        
        const surf_matrix2x2 &get_matrix() const {
            return m;
        }
		
        surf_transform& translate(const surf_point& pos) {
            v+=m*pos;
            return *this;
        }
        
        surf_transform& translate(surf_val x,surf_val y) {
            return translate(surf_point(x,y));
        }
		surf_transform translated(surf_val x,surf_val y) const {
			surf_transform res(*this);
			res.translate(x,y);
			return res;
		}
		surf_transform translated(const surf_point& pos) const  {
			return surf_transform(*this).translate(pos);
		}
        surf_transform& rotate(surf_val _a) {
            surf_val a = surf_val(M_PI) * _a / 180.0f;
            surf_val c = ::cosf(a);
            surf_val s = ::sinf(a);
            m*=surf_matrix2x2(c,s,-s,c);
            complex = true;
            return *this;
        }
        surf_transform& rotate(    surf::surf_vector2& dir){
            surf::surf_vector2 dirn = dir.normalized();
            float c = dirn.x;
            float s = dirn.y;
            m*=surf_matrix2x2(c,s,-s,c);
            complex = true;
            return *this;
        }


		surf_transform rotated(surf_val a) const {
			surf_transform res(*this);
			return surf_transform(*this).rotate(a);
		}
        surf_transform& scale(surf_val s) {
            m*=surf_matrix2x2(s,0,0,s);
            return *this;
        }
		surf_transform scaled(surf_val s) const {
            return surf_transform(*this).scale(s);
        }
        
		surf_transform scaled(surf_val sx, surf_val sy) const {
            return surf_transform(*this).scale(sx, sy);
        }
        
        surf_transform& scale(surf_val sx,surf_val sy) {
            m*=surf_matrix2x2(sx,0,0,sy);
            return *this;
        }
        
        surf_transform& skew(surf_val sy) {
            m*=surf_matrix2x2(1,0,tan(sy),1);
            return *this;
        }
        surf_transform& scale(const surf_point& s) {
            m*=surf_matrix2x2(s.x,0,0,s.y);
            return *this;
        }
        
        surf_transform  inverted() const {
            surf_transform res;
            res.m = m.inverted();
            res.v = v * -1;
            res.complex = complex;
            return res;
        }
		
        surf_point transform(const surf_point& vert) const {
            return v + (m * vert);
        }
		inline void transform(surf_val x,surf_val y,surf_val& ox,surf_val& oy) const {
			ox = v.x+m.matrix[0*2+0]*x + m.matrix[1*2+0]*y;
			oy = v.y+m.matrix[0*2+1]*x + m.matrix[1*2+1]*y;
		}
        inline void transform_nc(surf_val x,surf_val y,surf_val& ox,surf_val& oy) const {
			ox = v.x+m.matrix[0*2+0]*x;
			oy = v.y+m.matrix[1*2+1]*y;
		}
        inline void transform_notranslate(surf_val x,surf_val y,surf_val& ox,surf_val& oy) const {
			ox = m.matrix[0*2+0]*x;
			oy = m.matrix[1*2+1]*y;
		}
        bool is_complex() const { return complex; }
    };
	
END_NAMESPACE_SURF

#endif /* SURF_TRANSFORM2D_H_INCLUDED */
