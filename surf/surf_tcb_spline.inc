/**

 */



NAMESPACE_SURF
    
    template <class Point>
    inline surf_tcb_spline<Point>::surf_tcb_spline()
    {
        m_length = 0.0f;
        m_tension = 0.0f;
        m_continuity = 0.0f;
        m_bias = 0.0f;
    }


    template <class Point>
    inline void surf_tcb_spline<Point>::set_point(size_t i, const vector_type &pos) {
        m_points[i].pos = pos;

        if ((i+2)==m_points.size())
            calc_derivatives(i+1);
        calc_derivatives(i);
        if (i==1)
            calc_derivatives(0);

        recalc_length(8);
    }

    template <class Point>
    inline typename surf_tcb_spline<Point>::vector_type surf_tcb_spline<Point>::get(float t) const {
        size_t left,right;
        float k;
        return get(t,left,right,k);
    }

    
    template <class Point>
    inline void surf_tcb_spline<Point>::calc_derivatives(size_t indx) {
        if (m_points.size()<2) return;
        const vector_type& cur = m_points[indx].pos;
        if (indx>0) {
            const vector_type& prev = m_points[indx-1].pos;
            if (indx<(m_points.size()-1)) {
                const vector_type& next = m_points[indx+1].pos;
                const vector_type g1 = (cur - prev) * (1.0f + m_bias);
                const vector_type g2 = (next - cur) * (1.0f - m_bias);
                const vector_type g3 = g2 - g1;
                m_points[indx].ra = (g1 + g3 * ( 0.5f * (1.0f + m_continuity))) * (1.0f - m_tension);
                m_points[indx].rb = (g1 + g3 * ( 0.5f * (1.0f - m_continuity))) * (1.0f - m_tension);
            } else {
                m_points[indx].ra = ((cur - prev)*1.5f - m_points[indx-1].rb*0.5f) * (1.0f - m_tension);
                m_points[indx].rb = (cur - prev);
            }
        } else {
            const vector_type& next = m_points[indx+1].pos;
            m_points[indx].ra = (next - cur);
            m_points[indx].rb = ( (next - cur)*1.5f - m_points[indx+1].ra*0.5f) * (1.0f - m_tension);
        }
        //m_points[indx].ra.normalize();
        //m_points[indx].rb.normalize();
    }

    template <class Point>
    inline typename surf_tcb_spline<Point>::vector_type surf_tcb_spline<Point>::interpolate(const Point& p1,const Point& p2,float t) const {
        return p1.pos * (2.0f*t*t*t - 3.0f*t*t + 1.0f) + p1.rb * (t*t*t - 2.0f*t*t + t) +
                p2.pos * (-2.0f*t*t*t + 3.0f*t*t) + p2.ra * (t*t*t - t*t);
    }



    template <class Point>
    inline float surf_tcb_spline<Point>::get_pos_for_point(size_t index) const {
        if (index<m_points.size()) return m_points[index].time;
        return m_length;
    }

    template <class Point>
    inline void surf_tcb_spline<Point>::recalc_length(size_t num_iterations) {
        m_length = 0.0f;
        //const size_t num_iterations = 64;
        vector_type prev_pos = get(0.0f);
        for (size_t i=1;i<m_points.size();++i) {
            float step = M_PI/(num_iterations*2);
            float k = step;
            float segment_length = 0.0f;
            for (size_t j=0;j<num_iterations;++j) {
                float ks = sinf(k);
                vector_type pos = interpolate(m_points[i-1],m_points[i],ks);
                segment_length += (pos-prev_pos).length();
                prev_pos = pos;
                k+=step;
            }
            m_points[i].time = m_length + segment_length;
            m_length+=segment_length;
        }
    }

    template <class Point>
    inline float surf_tcb_spline<Point>::length_at(size_t idx) const {
        return get_pos_for_point(idx);
    }
    
    template <class Point>
    inline void   surf_tcb_spline<Point>::erase_last() {
        if (m_points.size() < 3) return;
        m_points.pop_back();
        m_length -= m_points.back().time;
        calc_derivatives(m_points.size()-1);
    }

    template <class Point>
    inline void    surf_tcb_spline<Point>::remove_point(size_t i) {
        if (i<m_points.size()) {
            m_points.erase(m_points.begin()+i);
            recalc_length(8);
            recalc();
            recalc_length(8);
        }
    }

    template <class Point>
    inline void surf_tcb_spline<Point>::clear() {
        m_points.clear();
        m_length = 0.0f;
    }

    template <class Point>
    inline void surf_tcb_spline<Point>::recalc() {
        if (m_points.size()>1) {
            for (size_t i=0;i<m_points.size();i++) {
                calc_derivatives(i);
                if (i>0)
                    calc_derivatives(i-1);
            }
            calc_derivatives(0);
        }
    }

    template <class vector_type>
    inline static vector_type unit(const vector_type& v) {
        surf::surf_val len = 1.0f / v.length();
        return v * len;
    }


    template <class Point>
    inline typename surf_tcb_spline<Point>::vector_type surf_tcb_spline<Point>::direction(float t,float dt) const {
        return unit((get(t+dt)-get(t-dt)));
    }
    


    template <class Point>
    inline typename surf_tcb_spline<Point>::vector_type surf_tcb_spline<Point>::interpolate_in_interval(float k, size_t i) const {
        sstl_assert(!m_points.empty());
        if (m_points.size()==1) return m_points.front().pos;
        return interpolate(m_points[i-1],m_points[i],k);
    }
    
END_NAMESPACE_SURF
