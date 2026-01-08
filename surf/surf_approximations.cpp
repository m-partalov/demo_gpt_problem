//
//
//

#include "surf_approximations.h"

NAMESPACE_SURF

ellipse_approximation::ellipse_approximation()
    :maxdiff(0.0)
    ,a(0.0)
    ,b(0.0)
{
}

ellipse_approximation::ellipse_approximation(double _maxdiff, double _a, double _b)
{
    ellipse_approximation();
    approximate(_maxdiff, _a, _b);
}
void ellipse_approximation::approximate(double _maxdiff, double _a, double _b)
{
    maxdiff=_maxdiff;
    a=_a;
    b=_b;
    angles.clear();
    std::list<double>::iterator l=angles.insert(angles.begin(), 0.0);
    std::list<double>::iterator r=angles.insert(angles.end(), M_PI_2);
    recursion(l, r);
}
int ellipse_approximation::one_quadrant_segments_count() const
{
    return (int)(angles.size()-1);
}
void ellipse_approximation::visit_down_quadrants(iface_segment_visitor& visitor, const surf_point& c0, const surf_val& corona) const
{
    size_t segment_counter=0;
    bool valid_pair=false;
    
    surf_point p1;
    surf_point p2;
    surf_point q1;
    surf_point q2;
    
    const surf_val& half=0.5*corona;
    
    for(std::list<double>::const_iterator itmm=angles.begin(); itmm!=angles.end(); ++itmm)
    {
        p1=p2;
        q1=q2;
        
        const double& cosinus=std::cos(*itmm);
        const double& sinus=std::sin(*itmm);
        
        p2.x=-(a-half)*cosinus + c0.x;
        p2.y=-(b-half)*sinus + c0.y;
        
        q2.x=-(a+half)*cosinus + c0.x;
        q2.y=-(b+half)*sinus + c0.y;
        
        if(valid_pair)
        {
            visitor.visit_segment(segment_counter++, p1, p2, q1, q2, c0);
        }
        else
        {
            valid_pair=true;
        }
    }
    
    for(std::list<double>::const_reverse_iterator itpm=++angles.rbegin(); itpm!=angles.rend(); ++itpm)
    {
        p1=p2;
        q1=q2;

        const double& cosinus=std::cos(*itpm);
        const double& sinus=std::sin(*itpm);
        
        p2.x=(a-half)*cosinus + c0.x;
        p2.y=-(b-half)*sinus + c0.y;
        
        q2.x=(a+half)*cosinus + c0.x;
        q2.y=-(b+half)*sinus + c0.y;

        
        if(valid_pair)
        {
            visitor.visit_segment(segment_counter++, p1, p2, q1, q2, c0);
        }
        else
        {
            valid_pair=true;
        }
    }
}

void ellipse_approximation::visit_left_down_quadrant(iface_segment_visitor& visitor, const surf_point& c0, const surf_val& corona) const
{
    size_t segment_counter=0;
    
    bool valid_pair=false;
    
    surf_point p1;
    surf_point p2;
    surf_point q1;
    surf_point q2;
    
    const surf_val& half=0.5*corona;
    
    for(std::list<double>::const_iterator itmm=angles.begin(); itmm!=angles.end(); ++itmm)
    {
        p1=p2;
        q1=q2;
        
        const double& cosinus=std::cos(*itmm);
        const double& sinus=std::sin(*itmm);
        
        p2.x=-(a-half)*cosinus + c0.x;
        p2.y=-(b-half)*sinus + c0.y;
        
        q2.x=-(a+half)*cosinus + c0.x;
        q2.y=-(b+half)*sinus + c0.y;
        
        if(valid_pair)
        {
            visitor.visit_segment(segment_counter++, p1, p2, q1, q2, c0);
        }
        else
        {
            valid_pair=true;
        }
    }
}

void ellipse_approximation::visit_right_down_quadrant(iface_segment_visitor& visitor, const surf_point& c0, const surf_val& corona) const
{
    size_t segment_counter=0;
    
    bool valid_pair=false;
    
    surf_point p1;
    surf_point p2;
    surf_point q1;
    surf_point q2;
    
    const surf_val& half=0.5*corona;
    
    for(std::list<double>::const_reverse_iterator itpm=angles.rbegin(); itpm!=angles.rend(); ++itpm)
    {
        p1=p2;
        q1=q2;
        
        const double& cosinus=std::cos(*itpm);
        const double& sinus=std::sin(*itpm);
        
        p2.x=(a-half)*cosinus + c0.x;
        p2.y=-(b-half)*sinus + c0.y;
        
        q2.x=(a+half)*cosinus + c0.x;
        q2.y=-(b+half)*sinus + c0.y;
        
        if(valid_pair)
        {
            visitor.visit_segment(segment_counter++, p1, p2, q1, q2, c0);
        }
        else
        {
            valid_pair=true;
        }
    }
}

const std::list<double>& ellipse_approximation::get_angles() const
{
    return angles;
}

double ellipse_approximation::difference(std::list<double>::iterator l, std::list<double>::iterator r)
{
    // две аппроксимирующие точки соединённые аппроксимирующим отрезком:
    // x(alfa)=  a*cos(alfa)
    // y(alfa)=  b*sin(alfa)
    // x(beta)=  a*cos(beta)
    // y(beta)=  b*sin(beta)
    
    //полярные углы концов аппроксимирующего отрезка лежащего на эллипсе.
    double alfa=*l;
    double beta=*r;
    
    //так как ненормированный тангенциальный вектор к эллипсу для угла gama выглядит так:
    // {-a*sin(gama), y(gama)=  b*cos(gama)}
    // то для того чтобы посчитать отклонение, нужно чтобы
    // угол наклона касательной совпадал с углом наклона апроксимирующего отрезка.
    // gama - угол при котором касательная к кривой эллипса паралельна
    // аппроксимирующему отрезку проходящему через две аппроксимирующие точки лежащие на эллипсе
    double tg_gama=(std::cos(alfa)-std::cos(beta)) / (std::sin(beta)-std::sin(alfa));
    
    // тут идут тупые тригонометрические преобразования
    // чтобы вытащить синус и косинус из тангенса не используя arctangens
    double square_tg_gama=tg_gama*tg_gama;
    
    double sin_gama=sqrt(square_tg_gama / (1+square_tg_gama));
    double cos_gama=sqrt(1 / (1+square_tg_gama));
    
    //точка касания касательной паралельной аппроксимирующему отрезку
    double x_gama=a*cos_gama;
    double y_gama=b*sin_gama;
    
    //каноническое уравнение прямой проходящей через апроксимирующие точки
    // Ax+By+C=0; Вычислим коэфиценты.
    
    double A=b*(std::sin(beta)-std::sin(alfa));
    double B=a*(std::cos(alfa)-std::cos(beta));
    double C=a*b*(std::sin(alfa)*std::cos(beta)-std::cos(alfa)*std::sin(beta));
    
    // расстояние от точки касания паралельной касательной(x_gama, y_gama)
    // до апроксимирующего отрезка
    return std::abs(A*x_gama+B*y_gama+C) / std::sqrt(A*A+B*B);
}
void ellipse_approximation::recursion(std::list<double>::iterator l, std::list<double>::iterator r)
{
    if( difference(l, r) > maxdiff )
    {
        std::list<double>::iterator m=angles.insert(r, 0.5*(*l+*r));
        recursion(l,m);
        recursion(m,r);
    }
}

END_NAMESPACE_SURF
