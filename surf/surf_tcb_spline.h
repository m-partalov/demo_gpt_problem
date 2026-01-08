/**
*/

#ifndef SURF_TCB_SPLINE2D_H
#define SURF_TCB_SPLINE2D_H

#include "surf_defs.h"
#include <vector>


NAMESPACE_SURF

    template <class vector_type_,class additional_data_=int> struct surf_tcb_point_data {
        vector_type_ pos;
        typedef vector_type_ vector_type;
        typedef additional_data_ additional_data;
        float   time;
        vector_type ra;
        vector_type rb;
        additional_data data;
    };


    template <class Point>
    class surf_tcb_spline
    {
    private:
        typedef typename Point::vector_type vector_type;
        typedef typename Point::additional_data additional_data;
        std::vector<Point> m_points;
        float m_length;
        void calc_derivatives(size_t indx);
        float m_tension;
        float m_continuity;
        float m_bias;
        vector_type interpolate(const Point& p1,const Point& p2,float t) const;

        inline float ease(float t, float a, float b) const {
          float k;
          float s = a + b;

          if (s == 0.0) return t;
          if (s > 1.0) {
            a = a / s;
            b = b / s;
          }
          k = 1.0 / (2.0 - a - b);
          if (t < a)
            return ((k / a) * t * t);
          else {
            if (t < 1.0 - b){
              return (k * (2 * t - a));
            } else {
              t = 1.0 - t;
              return (1.0 - (k / b) * t * t);
            }
          }
        }
    protected:
        void recalc();
    public:
        surf_tcb_spline();

        float length() const { return m_length;}
        size_t size() const { return m_points.size();}

        const vector_type& point(size_t i) const { return m_points[i].pos;}

        const additional_data& data(size_t i) const { return m_points[i].data; }
        additional_data& data(size_t i) { return m_points[i].data; }
        const additional_data& back_data() const { return m_points.back().data; }
        additional_data& back_data() { return m_points.back().data; }

        float poin_length(size_t i) const {
            if (i>0) return m_points[i].time - m_points[i-1].time;
            return m_points[i].time;
        }
        float length_at(size_t i) const;
        void set_point(size_t i,const vector_type& pos);

        vector_type get(float t) const;
        int get_index(float t) {
            for (int i= (int)m_points.size() - 1; i >= 0 ; --i)
            {
                if(m_points[i].time <= t)
                {
                    return i;
                }
            }
            return -1;
        }
        vector_type get(float t,size_t& left,size_t& right,float& k) const;
        vector_type interpolate_in_interval(float k, size_t i) const;
        float add(const vector_type& point);
        void   erase_last();
        void    remove_point(size_t i);

        void clear();

        void set_tension(float value) { m_tension=value;recalc();}
        void set_continuity(float value) { m_continuity=value;recalc();}
        void set_bias(float value) { m_bias = value;recalc();}

        vector_type direction(float t, float dt = 0.5f) const;
        vector_type direction(size_t left,size_t right, float k, float dt = 0.5f) const;
		
		bool empty() const { return m_points.empty();}
        vector_type& back() { return m_points.back().pos;}
        const vector_type& back() const { return m_points.back().pos;}
        const vector_type& front() const { return m_points.front().pos;}

        void    recalc_length(size_t num_iterations);
        float   get_pos_for_point(size_t index) const;
    };


    
    typedef surf_tcb_spline<surf_tcb_point_data<surf_vector2> > surf_tcb_spline2d;
    typedef surf_tcb_spline<surf_tcb_point_data<surf_vector3> > surf_tcb_spline3d;


template <class Point>
typename surf_tcb_spline<Point>::vector_type surf_tcb_spline<Point>::get(float t,size_t& left,size_t& right,float& k) const {
    if (m_points.size()==0) {
        sstl_assert(false);
        return surf_tcb_spline<Point>::vector_type();
    }
    if (m_points.size()==1 ) {
        left = 0;
        right = 0;
        k = 0.0f;
        return m_points.front().pos;
    }
    if (t<=m_points.front().time) {
        left = 0;
        right = 1;
        k = 0.0f;
        return m_points.front().pos;
    }
    if (t>=m_points.back().time) {
        left = m_points.size()-2;
        right = m_points.size()-1;
        k = 1.0f;
        return m_points.back().pos;
    }
    left = 0;
    right = m_points.size()-1;
    size_t i = ( left + right ) / 2;
    while (right != (left+1)) {
        if (t>=m_points[i].time) {
            left = i;
        } else {
            right = i;
        }
        sstl_assert(left!=right);
        i = ( left + right ) / 2;
    }
    
    k = (t-m_points[left].time) / (m_points[right].time - m_points[left].time);
    //k = ease(k,0,0);
    return interpolate(m_points[left],m_points[right],k);
}


    template <class Point>
    inline float surf_tcb_spline<Point>::add(const vector_type& point) {
        float len = m_points.empty() ? 0.0f : (m_points.back().pos-point).length();
        if (len <= 0.0f && !m_points.empty()) return len;
        m_points.resize(m_points.size()+1);
        m_points.back().pos = point;
        m_points.back().time =  m_length + len;
        calc_derivatives(m_points.size()-1);
        if (m_points.size()>1)
            calc_derivatives(m_points.size()-2);
        calc_derivatives(m_points.size()-1);
        if (m_points.size()<=2)
            calc_derivatives(0);
        m_length+=len;
        return len;
    }

    template <class Point>
    inline typename surf_tcb_spline<Point>::vector_type surf_tcb_spline<Point>::direction(size_t left,size_t right, float k, float dt ) const {
		sstl_assert(left < m_points.size());
        const Point& l = m_points[left];
		sstl_assert(right < m_points.size());
        const Point& r = m_points[right];

        const Point* l1 = &l;
        const Point* l2 = &r;
        const Point* r1 = &l;
        const Point* r2 = &r;

        float ll = k-dt;
        if (ll<l.time) {
            if (left) {
                l1 = &m_points[left-1];
                l2 = &l;
            } else {
                ll = l.time;
            }
        }
        float rr = k+dt;
        if (rr>r.time) {
            if (right!=m_points.size()-1) {
                r1 = &r;
                r2 = &m_points[right+1];
            } else {
                rr = r.time;
            }
        }

        float kl = (ll-l1->time) / ( l2->time - l1->time );
        float kr = (rr-r1->time) / ( r2->time - r1->time );
        return unit(interpolate(*r1,*r2,kr) - interpolate(*l1,*l2,kl));
    }

END_NAMESPACE_SURF

#include "surf_tcb_spline.inc"

#endif // SURF_TCB_SPLINE2D_H
