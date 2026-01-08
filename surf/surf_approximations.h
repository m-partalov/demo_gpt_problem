//
//
//

#ifndef SURF_APPROXIMATIONS_H
#define SURF_APPROXIMATIONS_H

#include "surf_defs.h"

NAMESPACE_SURF

class iface_segment_visitor
{
public:
    virtual void visit_segment(size_t segment_counter, const surf_point& p1, const surf_point& p2, const surf_point& q1, const surf_point& q2, const surf_point& c0)=0;
};

class ellipse_approximation
{
public:
    ellipse_approximation();
    
    // _maxdiff максимальное отклонение аппроксимации от идеала
    // _a - половинный размер элипса вдоль x,  _b - половинный размер элипса вдоль y
    ellipse_approximation(double _maxdiff, double _a, double _b);
    
    ellipse_approximation(const ellipse_approximation& copy)
    {
        operator=(copy);
    }
    ellipse_approximation & operator=(const ellipse_approximation& copy)
    {
        if(this == &copy) return *this;
        maxdiff=copy.maxdiff;
        a=copy.a;
        b=copy.b;
        angles=copy.angles;
        return *this;
    }
    
    void approximate(double _maxdiff, double _a, double _b);
    
    // кол-во аппроксимационных точек, чтобы можно было заранее выделить память под них
    int one_quadrant_segments_count() const;
    
    // c0 - координаты центра эллипса
    void visit_down_quadrants(iface_segment_visitor& visitor, const surf_point& c0, const surf_val& corona) const;
    void visit_left_down_quadrant(iface_segment_visitor& visitor, const surf_point& c0, const surf_val& corona) const;
    void visit_right_down_quadrant(iface_segment_visitor& visitor, const surf_point& c0, const surf_val& corona) const;
    
    const std::list<double>& get_angles() const;
private:
    double difference(std::list<double>::iterator l, std::list<double>::iterator r);
    void recursion(std::list<double>::iterator l, std::list<double>::iterator r);
    double maxdiff; 
    double a; 
    double b; 
    std::list<double> angles;
};

END_NAMESPACE_SURF

#endif // SURF_APPROXIMATIONS_H
