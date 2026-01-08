#ifndef SURF_CURVE_H
#define SURF_CURVE_H

#include "surf_defs.h"

NAMESPACE_SURF

class surf_curve : public surf_object {
public:
    void clear();

    void move_to( surf_point const &point );
    void line_to( surf_point const &point );
    void move_to( surf_val x, surf_val y) { move_to( surf_point(x,y) ); }
    void line_to( surf_val x, surf_val y) { line_to( surf_point(x,y) ); }

    void offset( surf_point const &offset );

    void draw( surf_context_ptr ctx );

    void    reserve( size_t num_lines ) { data.reserve(num_lines*2); }
    size_t  points_count()const {return data.size();}
private:
    typedef std::vector<surf_point> data_ctr;
    data_ctr data;
    surf_point  m_crnt;
};
typedef sstl::shared_ptr<surf_curve> surf_curve_ptr;

END_NAMESPACE_SURF

#endif
