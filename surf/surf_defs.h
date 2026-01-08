#ifndef __SURF_DEFS_H_INCLUDED
#define __SURF_DEFS_H_INCLUDED

#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <sstl/sstl_defs.h>
#include <sstl/sstl_shared_ptr.h>
#include <sstl/sstl_functional.h>
#include <list>
#include <sstream>
#include <sstl/sstl_array.h>
#include <sstl/sstl_type_info.h>

#include <sstl/sstl_logs.h>
#include <sstl/sstl_buffer.h>

#include <float.h>
#include <stdio.h>
#include "sqc/sqc_logs.h"



///////////// settings //////////////////

/// show on-screen info
//#define TEST_PERFORMANCE
/// draw rect around text
// #define SURF_DEBUG_FONT_RECTS

/////////////////////////////////////////
/// debug configs

//#define SURF_DEBUG_FONT_RECTS
//#define SURF_DEBUG_LOWRES_TEXTURES

//
//
//

namespace sqc { namespace json {
struct json_value;
} }

#define NAMESPACE_SURF  namespace surf {
#define END_NAMESPACE_SURF }

#define NAMESPACE_MATH_CORE namespace math { namespace core {
#define END_NAMESPACE_MATH_CORE } }

/// @namespace surf graphics library namespace

/// @ingroup sqc_base
NAMESPACE_SURF


#ifndef SQC_EXPORTER
#define USE_3x4_ANIMATION_MATRIX
#endif

typedef unsigned char  surf_byte;
typedef unsigned short surf_word;
typedef unsigned int   surf_dword;
typedef unsigned long long surf_ddword;

//typedef std::basic_string<surf_byte, std::char_traits<surf_byte>, std::allocator<surf_byte> > surf_raw_data;
typedef sstl::sstl_buffer surf_raw_data;

typedef float surf_val;

inline bool is_equal(const surf_val &a, const surf_val &b)
{
	if(a==b) return true;
    
	int ae,be;
	double an=frexp(a,&ae);
	double bn=frexp(b,&be);
    
	if(abs(ae-be)>1) return false;
	else if(ae>be) an *= 2;
	else if(be>ae) bn *=2;
    
	if(fabs(an-bn) <= 100*FLT_EPSILON) return true;
	return false;
}
inline bool is_not_equal(const surf_val &a, const surf_val &b)
{
	return !is_equal(a, b);
}
inline bool is_less(const surf_val &a, const surf_val &b)
{
	return is_not_equal(a, b) && (a<b);
}
inline bool is_more(const surf_val &a, const surf_val &b)
{
	return is_not_equal(a, b) && (a>b);
}
inline bool is_less_or_equal(const surf_val &a, const surf_val &b)
{
	return (a<b) || is_equal(a, b);
}
inline bool is_more_or_equal(const surf_val &a, const surf_val &b)
{
	return (a>b) || is_equal(a, b);
}

typedef sstl::string surf_string;

typedef sstl::function<void()> surf_callback;

enum surf_orientation {
    orientation_portrait,
    orientation_landscape,
    orientation_portrait_inv,
    orientation_landscape_inv
};


//#pragma pack(push,1)

template< class > struct surf_size_t;

template <class T>
struct surf_point_t {

    T    x, y;
    
    surf_point_t()  : x( 0 ), y ( 0 )
    {}
    
    surf_point_t( T xx, T yy )  : x (xx), y ( yy )
    {}

    surf_point_t( T const &o )  : x (o.x), y ( o.y )
    {}
    
    template <class Y>
    surf_point_t( surf_point_t<Y> const &o )  : x (o.x), y ( o.y )
    {}
    
    template <class Y>
    explicit surf_point_t( Y const &o )  : x (o.x), y ( o.y )
    {}
    
    surf_point_t operator +( const surf_point_t &o ) const  {
        return surf_point_t( x + o.x, y + o.y );
    }
    
    const surf_point_t &operator +=( const surf_point_t &o )  {
        x += o.x;
        y += o.y;
        return *this;
    }
    
    surf_point_t operator +( const surf_size_t< T > &other_size ) const  {
        surf_point_t result = *this;
        return result += other_size;
    }
    
    surf_point_t &operator +=( const surf_size_t< T > &other_size )  {
        x += other_size.cx;
        y += other_size.cy;
        return *this;
    }
    
    /// Dot products this vector with an other vector.
    T dot(const surf_point_t& v) const  {return x * v.x + y * v.y;}
    
    /// Dot products this vector with an other vector.
    static T dot(const surf_point_t& vector1, const surf_point_t& vector2)  { return vector1.x*vector2.x + vector1.y*vector2.y; }
    T cross(const surf_point_t& v) const  { return x * v.y - y * v.x;}
    surf_point_t operator -( const surf_point_t &o ) const  {
        return surf_point_t( x - o.x, y - o.y );
    }

    surf_point_t get_perp() const  { return surf_point_t(-y,x);}
    surf_point_t get_r_perp() const  { return surf_point_t(y,-x);}

    surf_point_t operator *( const surf_point_t &o ) const  {
        return surf_point_t( x * o.x, y * o.y );
    }

    surf_point_t operator /( const surf_point_t &o ) const  {
        return surf_point_t( x / o.x, y / o.y );
    }
    
    surf_point_t operator -() const  {
        return surf_point_t(-x, -y);
    }
    
    surf_point_t operator -( const surf_size_t< T > &other_size ) const  {
        surf_point_t result = *this;
        return result -= other_size;
    }

    const surf_point_t &operator -=( const surf_point_t &o )  {
        x -= o.x;
        y -= o.y;
        return *this;
    }
    
    surf_point_t &operator -=( const surf_size_t< T > &other_size )  {
        x -= other_size.cx;
        y -= other_size.cy;
        return *this;
    }
    
    surf_point_t const &operator /= ( T val )  {
        x/=val;
        y/=val;
        return *this;
    }
    
    surf_point_t const &operator *= ( const T val )  {
        x*=val;
        y*=val;
        return *this;
    }
    surf_point_t operator / (const T val ) const  {
        surf_point_t    result( *this );
        result /= val;
        return result;
    }
    
    surf_point_t operator * (const T val ) const  {
        surf_point_t    result( *this );
        result *= val;
        return result;
    }
    
    bool operator == ( const surf_point_t &o ) const  {
        return x == o.x && y == o.y;
    }

    bool operator != ( const surf_point_t &o ) const  {
        return ! operator == ( o );
    }
    
	surf_val length() const  {
		return sqrt(x*x+y*y);
	}
    
    surf_val squared_length() const  { return x*x + y*y; }
	
	surf_point_t& normalize()  {
		surf_val iLen = 1.0/length();
		x*=iLen;
		y*=iLen;
		return *this;
	}

    surf_point_t normalized() const  {
        surf_point_t res = *this;
        res.normalize();
        return res;
    }
    
    //surf_val dir() const { return atan2f(x, -y); }
    
    void rotate(surf_val angle) {
        T xx,yy;
        
        xx = x * std::cos(angle) -  y * std::sin(angle);
        yy = x * std::sin(angle) + y * std::cos(angle);
        
        x = xx;
        y = yy;
    }
};

template <class T>
struct surf_size_t {
    surf_size_t() : cx( 0 ), cy( 0 ) {
    }
    template <class U>
    explicit surf_size_t( const U &o ) : cx( o.cx ), cy( o.cy ) {
    }
    template <class U>
    surf_size_t( const surf_size_t<U> &o ) : cx( o.cx ), cy( o.cy ) {
    }
    surf_size_t( T cxx, T cyy ) : cx( cxx ), cy( cyy ) {
    }
    
    surf_size_t operator +( const surf_size_t &other ) const {
        return surf_size_t( cx + other.cx, cy + other.cy );
    }
    
    surf_size_t &operator +=( const surf_size_t &other ) {
        cx += other.cx;
        cy += other.cy;
        return *this;
    }
    
    surf_size_t operator *( const surf_size_t &scale ) const {
        return surf_size_t( cx * scale.cx, cy *scale.cy );
    }
    
    template <class scalar_t>
    surf_size_t operator *( scalar_t scale ) const {
        return surf_size_t( cx * scale, cy *scale );
    }
    template <class scalar_t>
    surf_size_t operator /( scalar_t scale ) const {
        return surf_size_t( cx / scale, cy /scale );
    }
    template <class U>
    surf_size_t operator = ( const U& v ) {
//        if (&v!=this) {
            cx = v.cx;
            cy = v.cy;
//        }
        return *this;
    }
    
    surf_size_t &operator *=( T scale ) {
        cx *= scale;
        cy *= scale;
        return *this;
    }
    surf_size_t &operator *=( const surf_size_t &scale ) {
        cx *= scale.cx;
        cy *= scale.cy;
        return *this;
    }
    
    bool operator == ( const surf_size_t &o ) const {
        return cx == o.cx && cy == o.cy;
    }

    bool operator != ( const surf_size_t &o ) const {
        return cx != o.cx || cy != o.cy;
    }
    
    T square() const {
        return cx * cy;
    }
    
    T    cx, cy;
};

template <class T>
struct surf_rect_t {
    surf_rect_t() : x( 0 ), y( 0 ), cx( 0 ), cy( 0 ) 
    {
    }
    template <class Y>
    surf_rect_t( surf_rect_t<Y> const &o ) : x( o.x ), y( o.y ), cx( o.cx ), cy( o.cy ) 
    {
    }
    template <class Y>
    explicit surf_rect_t( surf_size_t<Y> const &s ) : x( 0 ), y( 0 ), cx( s.cx ), cy( s.cy ) 
    {
    }
    template <class Y>
    explicit surf_rect_t( surf_point_t<Y> const &p ) : x( p.x ), y( p.y ), cx( 0 ), cy( 0 ) 
    {
    }
    template <class Y>
    surf_rect_t( surf_point_t<Y> const &p1, surf_point_t<Y> const &p2 ) : x( p1.x ), y( p1.y ), cx( p2.x-p1.x ), cy( p2.y-p1.y ) 
    {
    }
    template <class Y>
    surf_rect_t( surf_point_t<Y> const &p, surf_size_t<Y> const &s ) : x( p.x ), y( p.y ), cx( s.cx ), cy( s.cy ) 
    {
    }

    surf_rect_t( T xx, T yy, T cxx, T cyy )
        : x( xx ), y( yy ), cx( cxx ), cy( cyy )
    {
    }
    
    bool    point_in_rect( const surf_point_t<T> &point ) const {
        return x <= point.x && y <= point.y && x+cx > point.x && y + cy > point.y;
    }
    
    template <class Y>
    inline bool is_intercepted( const surf_rect_t<Y> &rect ) const {
        return ( left() <= rect.right() ) &&
            ( bottom() <= rect.top() ) &&
            ( right() >= rect.left() ) &&
            ( top() >= rect.bottom() );
    }
    template <class Y>
    bool    rect_intersect_rect( const surf_rect_t<Y> &rect ) const {
        if( x >= rect.x + rect.cx ) return false;
        if( x + cx <= rect.x ) return false;
        if( y >= rect.y + rect.cy ) return false;
        if( y + cy <= rect.y ) return false;
        
        return  true;
    }
    template <class Y>
    bool intersect_rect( surf_rect_t<Y> &result_rect, const surf_rect_t<Y> &o ) const {
        int l = ( o.x > x ) ? o.x : x;
        int r = ( (o.x+o.cx) < (x+cx) ) ? (o.x+o.cx) : (x+cx);
        if( (r - l) < 1 )
            return false;
        
        int b = ( o.y > y ) ? o.y : y;
        int t = ( (o.y+o.cy) < (y+cy) ) ? (o.y+o.cy) : (y+cy);
        
        if( (t - b) < 1 )
            return false;
        
        result_rect.x = l;
        result_rect.y = b;
        result_rect.cx = (r - l);
        result_rect.cy = (t - b);

        return true;
    }
    
    template <class Y>
    bool is_inside( const surf_rect_t<Y> &rect ) const {
        return ( left() >= rect.left() &&
                 bottom() >= rect.bottom() &&
                 right() <= rect.right() &&
                 top() <= rect.top() 
                );
    }

    bool is_zero() const {
        return ( cx == 0 && cy == 0 );
    }

    bool is_empty() const {
        return ( cx == 0 || cy == 0 );
    }

    bool is_valid() const {
        return ( cx >= 0 && cy >= 0 );
    }

    inline T left() const {
        return x;
    }
    inline T bottom() const {
        return y;
    }
    inline T right() const {
        return x+cx;
    }
    inline T top() const {
        return y+cy;
    }
    
    surf_point_t<T> pos() const {
        return surf_point_t<T>( x, y );
    }
    surf_size_t<T> size() const {
        return surf_size_t<T>( cx, cy );
    }
    
    surf_point_t<T> bottom_left() const {
        return surf_point_t<T>( x, y );
    }
	surf_point_t<T> bottom_right() const {
        return surf_point_t<T>( x+cx, y );
    }
	surf_point_t<T> bottom_center() const {
        return surf_point_t<T>( x+cx/2, y );
    }
    surf_point_t<T> top_left() const {
        return surf_point_t<T>( x, y+cy );
    }
	surf_point_t<T> top_right() const {
        return surf_point_t<T>( x+cx, y+cy );
    }
	surf_point_t<T> top_center() const {
        return surf_point_t<T>( x+cx/2, y+cy );
    }
    surf_point_t<T> center() const {
        return surf_point_t<T>( x+cx/2, y+cy/2 );
    }
	    
    surf_rect_t operator + (surf_point_t<T> const &point ) const {
        surf_rect_t   result( *this );
        result+=point;
        return result;
    }

    surf_rect_t operator +( const surf_rect_t &delta_rect ) const {
        surf_rect_t result = *this;        
        return result += delta_rect;
    }

    surf_rect_t operator -( const surf_rect_t &delta_rect ) const {
        surf_rect_t result = *this;
        return result -= delta_rect;
    }
    
    surf_rect_t operator +( const surf_size_t< T > &delta_size ) const {
        surf_rect_t result = *this;        
        return result += delta_size;
    }
    
    surf_rect_t operator - (surf_point_t<T> const &point ) const {
        surf_rect_t   result( *this );
        result-=point;
        return result;
    }
    
    surf_rect_t &operator += (surf_point_t<T> const &point ) {
        x += point.x;
        y += point.y;
        return *this;
    }
    
    surf_rect_t &operator +=( const surf_rect_t &delta_rect ) {
        x += delta_rect.x;
        y += delta_rect.y;
        cx += delta_rect.cx;
        cy += delta_rect.cy;
        return *this;
    }
    
    surf_rect_t &operator -=( const surf_rect_t &delta_rect ) {
        x -= delta_rect.x;
        y -= delta_rect.y;
        cx -= delta_rect.cx;
        cy -= delta_rect.cy;
        return *this;
    }

    surf_rect_t &operator +=( const surf_size_t< T > &delta_size ) {
        cx += delta_size.cx;
        cy += delta_size.cy;
        return *this;
    }
    
    surf_rect_t &operator -= (surf_point_t<T> const &point ) {
        x -= point.x;
        y -= point.y;
        return *this;
    }
	
	/// scale rect
    template <class U>
	surf_rect_t &operator *= ( U val ) {
		x*=val;
		y*=val;
		cx*=val;
		cy*=val;
		return *this;
	}
    
    template <class U>
    surf_rect_t operator * ( U val ) const {
		surf_rect_t res(*this);
		res*=val;
		return res;
	}
    
    /// scale rect
	surf_rect_t &operator /= ( T val ) {
		x/=val;
		y/=val;
		cx/=val;
		cy/=val;
		return *this;
	}
    
    surf_rect_t operator / ( T val ) {
		surf_rect_t res(*this);
		res/=val;
		return res;
	}


    surf_rect_t operator * ( const surf_point_t< T >& point ) const {
        surf_rect_t result( *this );
        return result *= point;
    }

    surf_rect_t operator * ( const surf_size_t< T >& delta_size ) const {
        surf_rect_t result( *this );
        return result *= delta_size;
    }

    surf_rect_t operator / ( const surf_point_t< T >& point ) const {
        surf_rect_t result( *this );
        return result /= point;
    }

    surf_rect_t operator / ( const surf_size_t< T >& delta_size ) const {
        surf_rect_t result( *this );
        return result /= delta_size;
    }

    surf_rect_t &operator *= ( const surf_point_t< T >& point ) {
        x *= point.x;
        y *= point.y;
        return *this;
    }

    surf_rect_t &operator *=( const surf_size_t< T >& delta_size ) {
        cx *= delta_size.cx;
        cy *= delta_size.cy;
        return *this;
    }

    surf_rect_t &operator /=( const surf_point_t< T >& point ) {
        x /= point.x;
        y /= point.y;
        return *this;
    }

    surf_rect_t &operator /=( const surf_size_t< T >& delta_size ) {
        cx /= delta_size.cx;
        cy /= delta_size.cy;
        return *this;
    }


    void union_rect( surf_rect_t const &o ) {
        T l = ( o.x < x ) ? o.x : x;
        T b = ( o.y < y ) ? o.y : y;
        T r = ( (o.x+o.cx) > (x+cx) ) ? (o.x+o.cx) : (x+cx);
        T t = ( (o.y+o.cy) > (y+cy) ) ? (o.y+o.cy) : (y+cy);
        
        x = l;
        y = b;
        cx = r - l;
        cy = t - b;
    }
    
    void intersection_rect( surf_rect_t const &o ) {
        T l = ( o.x > x ) ? o.x : x;
        T b = ( o.y > y ) ? o.y : y;
        T r = ( (o.x+o.cx) < (x+cx) ) ? (o.x+o.cx) : (x+cx);
        T t = ( (o.y+o.cy) < (y+cy) ) ? (o.y+o.cy) : (y+cy);
        
        x = l;
        y = b;
        cx = r - l;
        cy = t - b;
        if (cx<0 || cy<0) {
            cx = 0; cy = 0;
        }
    }
    
    bool full_overlap( const surf_rect_t& r ) const {
        return x <= r.x && y<=r.y &&
        right() >= r.right() && top() >= r.top();
    }
	
    bool operator == ( const surf_rect_t &rect ) const {
        return ( x == rect.x && y == rect.y && cx == rect.cx && cy == rect.cy );
    }
    
    bool equal ( const surf_rect_t &other ) const {
        return ( std::abs(x - other.x) <= 0.05 ) && ( std::abs(y - other.y) <= 0.05 ) && ( std::abs(cx - other.cx) <= 0.05 ) && ( std::abs(cy - other.cy) <= 0.05 );
    }

    bool operator != ( const surf_rect_t &rect ) const {
        return ( x != rect.x || y != rect.y || cx != rect.cx || cy != rect.cy );
    }
    
    /// extend rect for include given point
    void    extend( const surf_point_t<T>& p ) {
        if (p.x<left()) { cx += left() - p.x ; x = p.x; }
        else if (p.x > right()) { cx += p.x - right(); }
        if (p.y<bottom()) { cy += bottom()-p.y; y = p.y; }
        else if (p.y>top()) { cy += p.y - top(); }
    }
    
    // extend rect by another rect
    void    extend( const surf_rect_t &rect) {
        T x_max = x + cx > rect.x + rect.cx ? x + cx : rect.x + rect.cx;
        T x_min = x < rect.x ? x : rect.x;

        T y_max = y + cy > rect.y + rect.cy ? y + cy : rect.y + rect.cy;
        T y_min = y < rect.y ? y : rect.y;
        
        x = x_min;
        y = y_min;
        cx = x_max - x_min;
        cy = y_max - y_min;
    }
    
    void scale_from_center(const surf_point_t< T >& scale) {
        surf_point_t<T> center(x + cx/2, y + cy/2);
        cx *= scale.x;
        cy *= scale.y;
        x = center.x - cx/2;
        y = center.y - cy/2;
    }
    
    T square() const {
        return cx * cy;
    }
    
    T    x, y, cx, cy;
    
    bool operator > (const surf_size_t<int>& size) const {
        return cx > size.cx && cy > size.cy;
    }
    
    bool operator < (const surf_size_t<int>& size) const {
        return cx < size.cx && cy < size.cy;
    }

    bool operator > (const surf_rect_t<T>& that) const {
        return cx > that.cx && cy > that.cy;
    }
    
    bool operator < (const surf_rect_t<T>& that) const {
        return cx < that.cx && cy < that.cy;
    }
    
    surf_rect_t<T>& operator=(const surf_rect_t<T>& that) {
            if (this == &that) {
                return *this;
            }
            x = that.x;
            y = that.y;
            cx = that.cx;
            cy = that.cy;
    
            return *this;
    }
    
};

typedef surf_point_t<double> surf_dpoint;

typedef surf_point_t<surf_val> surf_point;
typedef surf_size_t<surf_val> surf_size;
typedef surf_rect_t<surf_val> surf_rect;

typedef surf_point_t<int> surf_npoint;
typedef surf_size_t<int> surf_nsize;
typedef surf_rect_t<int> surf_nrect;

typedef surf_point surf_vector2;
struct surf_vector3;
    
struct surf_matrix4x4;
struct surf_matrix3x3;

class surf_3d_camera;
struct surf_viewport;
struct surf_aabb;
struct surf_bounding_sphere;

static const surf_vector2 up(0, 1);
static const surf_vector2 down(0, -1);
static const surf_vector2 left(1, 0);
static const surf_vector2 right(-1, 0);

struct surf_color {
	explicit surf_color(surf_dword v, surf_val a = 1) 
	: r( hc(v,16) ), g( hc(v, 8) ), b( hc(v, 0) ), a( a )
    {
    	
    }
    surf_color()  : r( 0 ), g( 0 ), b( 0 ), a( 1 ) {
    }
    surf_color( surf_color const &o )  : r( o.r ), g( o.g ), b( o.b ), a( o.a ) {
    }
    surf_color( surf_val rr, surf_val gg, surf_val bb, surf_val aa ) ;

    surf_val    r, g, b, a;
	
	/// operators
	surf_color operator * ( surf_val k ) const {
		return surf_color( r*k, g*k, b*k, a*k );
	}
    surf_color& operator *= ( surf_val k )  {
        r *= k; g*=k; b*=k; a*=k;
		return *this;
	}
	surf_color operator * ( const surf_color& clr ) const {
		return surf_color( r*clr.r, g*clr.g, b*clr.b, a*clr.a );
	}
    surf_color& operator *= (const surf::surf_color& c) {
        r*=c.r;
        g*=c.g;
        b*=c.b;
        a*=c.a;
        return *this;
    }

	surf_color operator + ( const surf_color& clr ) const {
		return surf_color( r+clr.r, g+clr.g, b+clr.b, a+clr.a );
	}
	bool operator == ( const surf_color& other ) const {
		return r == other.r && a == other.a && g == other.g && b == other.b;
	}
    bool equal ( const surf_color& other ) const {
        return (std::abs( r - other.r ) < 0.05) && (std::abs( a - other.a ) < 0.05) && (std::abs( g - other.g ) < 0.05) && (std::abs( b - other.b ) < 0.05);
    }
    bool operator != ( const surf_color& other ) const {
		return !(*this == other);
	}

	static surf_val hc(surf_dword v, surf_dword shift )
	{
        surf_dword p = v;
        p = (v >> shift) & 0x0000FF;
        return p*  1.0f/255.0f;
    }
    
    static const surf_color white;
    static const surf_color gray;
    static const surf_color black;
    static const surf_color red;
    static const surf_color green;
    static const surf_color blue;
    static const surf_color whiteTransparent;
    static const surf_color blackTransparent;
};

class surf_byte_color : public surf_color {
public:
    surf_byte_color( surf_byte rr, surf_byte gg, surf_byte bb, surf_byte aa ) : surf_color( rr* 1.0f/255.f, gg* 1.0f/255.f, bb* 1.0f/255.f, aa* 1.0f/255.f ) {
    }
};


//
class surf_object {
public:
	surf_object() = default;
	virtual ~surf_object() = default;
private:
    // non-copyable
    surf_object( const surf_object & );
    surf_object const &operator=( surf_object const & );
};

struct SURF_LOG_INFO
{
    static constexpr const char* get_log_tag()
    {
        return "SURF";
    }
};

#define surf_log( level )   sqc_log(level, SURF_LOG_INFO)
typedef sqc_log<sstl::log_level_verbose, SURF_LOG_INFO, true> _surf_verbose;
typedef sqc_log<sstl::log_level_info, SURF_LOG_INFO,    true> surf_info;
typedef sqc_log<sstl::log_level_warning, SURF_LOG_INFO, true> surf_warning;
typedef sqc_log<sstl::log_level_error, SURF_LOG_INFO,   true> surf_error;
typedef sqc_log<sstl::log_level_fatal, SURF_LOG_INFO,   true> surf_fatal;
inline _surf_verbose surf_verbose()
{
    return _surf_verbose::get_log_by_log_category(log_cat_t::surf);
}

//#define surf_verbose()     if(::sstl::log_level_verbose <= ::sstl_minumum_log_level && log_categories.is_log_category_on(log_cat_t::surf)) \
//sqc_log_entry(::sstl::log_level_verbose, "SURF", log_cat_t::surf).get_stream()


#define surf_endl()         sqc_endl()


template <class T> inline
std::ostream &operator << ( std::ostream &o, surf_point_t<T> const &p ) {
    return o << "{" << p.x << ", " << p.y << "}";
}

template <class T> inline
std::ostream &operator << ( std::ostream &o, surf_size_t<T> const &s ) {
    return o << "{" << s.cx << ", " << s.cy << "}";
}

template <class T> inline
std::ostream &operator << ( std::ostream &o, surf_rect_t<T> const &r ) {
    return o << "{" << r.bottom_left() << ", " << r.size() << "}";
}

inline std::ostream &operator << ( std::ostream &o, const void* ptr ) {
    char buf[64] = {0};
    snprintf(buf, 64, "%p", (ptr) );
    return o << buf;
}

inline surf_string val_to_string( const surf::surf_point& p )
{
    std::ostringstream ss;
    ss << "(" << p.x << "," << p.y << ")";
    return ss.str();
}

enum surf_draw_string_halign_type {
    draw_string_alignment_left            = (0 << 0),
    draw_string_alignment_center          = (1 << 0),
    draw_string_alignment_right           = (2 << 0),
    draw_string_alignment_justify         = (3 << 0),
	draw_string_alignment_mask            = (3 << 0)
};

enum surf_draw_string_valign_type {
    draw_string_valignment_top            = (0 << 2),
    draw_string_valignment_bottom         = (1 << 2),
    draw_string_valignment_center         = (2 << 2),
	draw_string_valignment_mask           = (3 << 2)
};

enum draw_string_truncation_type {
    draw_string_truncation_tail           = (0 << 8),
    draw_string_truncation_head           = (1 << 8),
    draw_string_truncation_middle         = (2 << 8),
	draw_string_truncation_disabled       = (3 << 8),
	draw_string_truncation_mask           = (3 << 8)
};

enum draw_string_line_spacing_type {
    draw_string_line_spacing_shift        = 11,
    draw_string_line_spacing_100_perc     = (0 << draw_string_line_spacing_shift),
    draw_string_line_spacing_40_perc      = (1 << draw_string_line_spacing_shift),
    draw_string_line_spacing_50_perc      = (2 << draw_string_line_spacing_shift),
    draw_string_line_spacing_60_perc      = (3 << draw_string_line_spacing_shift),
    draw_string_line_spacing_70_perc      = (4 << draw_string_line_spacing_shift),
    draw_string_line_spacing_80_perc      = (5 << draw_string_line_spacing_shift),
    draw_string_line_spacing_90_perc      = (6 << draw_string_line_spacing_shift),
    draw_string_line_spacing_110_perc     = (7 << draw_string_line_spacing_shift),
    draw_string_line_spacing_120_perc     = (8 << draw_string_line_spacing_shift),
    draw_string_line_spacing_130_perc     = (9 << draw_string_line_spacing_shift),
	draw_string_line_spacing_mask         = (0xf << draw_string_line_spacing_shift)
};

enum surf_draw_string_flag {
    draw_string_single_line               = (0 << 4),
    draw_string_multi_line                = (1 << 4),
    draw_string_lines_mask                = (3 << 4),
    
    draw_string_draw_shadow_disabled      = (0 << 6),
    draw_string_draw_shadow_enabled       = (1 << 6),
    draw_string_draw_shadow_mask          = (1 << 6),
    
    draw_string_adjust_font_size_disabled = (0 << 7),
    draw_string_adjust_font_size_enabled  = (1 << 7),
    draw_string_adjust_font_size_mask     = (1 << 7),
    
    draw_string_underlined                = (1 << 10),
    draw_string_align_baseline            = (1 << 16),
	draw_string_ignore_valign             = (1 << 17),
    draw_string_accurate_wrapping         = (1 << 18),
    draw_string_tab_single_word           = (1 << 19),
    
    draw_string_force_single_line         = (1 << 20), 
    draw_string_real_single_line_adjust   = (1 << 21),
    draw_string_timer                     = (1 << 22),
    draw_string_align_numerical           = (1 << 23),
    draw_string_not_use_reverse_ratio     = (1 << 24),
    draw_string_arabic                    = (1 << 25),
};
    

typedef surf_dword surf_draw_string_flags;


enum surf_tile_flags {
    tile_flag_none = 0,
    tile_flag_horz = 1,
    tile_flag_vert = 2,
	tile_flag_both = 3
};

enum surf_draw_image_flag {
    draw_image_rotated = 4,
    draw_image_mirrored = 8,
    draw_image_v_mirrored = 16,
    draw_mask_stretched = 32,
    draw_ignoring_blend = 64
};

typedef unsigned surf_draw_image_flags;

enum surf_stencil_func {
    surf_stencil_never,
    surf_stencil_less,
    surf_stencil_lequal,
    surf_stencil_greater,
    surf_stencil_gequal,
    surf_stencil_equal,
    surf_stencil_notequal,
    surf_stencil_always
};

enum surf_stencil_op {
    surf_stencil_keep,
    surf_stencil_zero,
    surf_stencil_replace,
    surf_stencil_incr,
    surf_stencil_incr_wrap,
    surf_stencil_decr,
    surf_stencil_decr_wrap,
    surf_stencil_invert
};


enum surf_brush_blend_ {
    surf_brush_mode_unknown = -1,
    surf_brush_mode_mask_alpha = 0,		///< use src alpha only
    surf_brush_mode_multiply   = 1,		///< use src color as multiplicator
    surf_brush_mode_additive   = 2,		///< use src color plus brush
    surf_brush_mode_overlay    = 3,     ///< combines src color, specially modified mask texture and brush
    surf_brush_mode_mask_inv_alpha = 4,	///< use src inversed alpha only
    surf_brush_mode_custom      = 5,

    surf_brush_mode_rotate	   = 1 << 8,	///< rotate brush (90)
    //surf_brush_mode_draw_to_target = 1 << 9, ///< for internal use only
    surf_brush_mode_mirror_vertical = 1 << 10,

    surf_brush_mode_unit_offset = 11,
    surf_brush_mode_unit_mask = 7 << surf_brush_mode_unit_offset
};

enum surf_blend_type {
    surf_blend_premultiplied = 0,       /// default, color = dest_color * ( 1 - alpha ) + source_color
                                        /// (dest - pixel on the screen, source - pixel in the image which is being imposed)
    surf_blend_alpha,                   /// color = dest_color * ( 1 - alpha ) + source_color * alpha
    surf_blend_alpha_additive,           /// color = dest_color + source_color * alpha
    surf_blend_disabled                 /// disable blend
    ,
    surf_blend_multiply,
    surf_blend_screen,
    surf_blend_additive,
};

extern const surf_dword surf_brush_blend_mask;

typedef surf_dword surf_brush_mode;

inline
surf_draw_image_flags make_tile_flag( bool h, bool v ) {
    surf_draw_image_flags r = tile_flag_none;
    if( h ) r |= tile_flag_horz;
    if( v ) r |= tile_flag_vert;
    
    return ( r );
}

class surf_font;
typedef sstl::shared_ptr<surf_font> surf_font_ptr;

class surf_vbuffer;
typedef sstl::shared_ptr<surf_vbuffer> surf_vbuffer_ptr;
class surf_ibuffer;
typedef sstl::shared_ptr<surf_ibuffer> surf_ibuffer_ptr;
class surf_uniforms_buffer;
typedef sstl::shared_ptr<surf_uniforms_buffer> surf_uniforms_buffer_ptr;
class surf_mesh;
typedef sstl::shared_ptr<surf_mesh> surf_mesh_ptr;
typedef std::list<surf_mesh_ptr>    surf_mesh_list;
class surf_vshader;
typedef sstl::shared_ptr<surf_vshader> surf_vshader_ptr;
class surf_fshader;
typedef sstl::shared_ptr<surf_fshader> surf_fshader_ptr;
class surf_shader_program;
typedef sstl::shared_ptr<surf_shader_program> surf_shader_program_ptr;
class surf_double_buffer;
typedef sstl::shared_ptr<surf_double_buffer> surf_double_buffer_ptr;
struct surf_vertex_declaration;
struct surf_transform;

class surf_graphics_server;

struct surf_create_image_info;

class surf_context;
typedef surf_context* surf_context_ptr;

struct surf_9way_info {
    int offset_left;
    int offset_right;
    int offset_top;
    int offset_bottom;
    surf_draw_image_flags  tile_flag;
	bool draw_center;
    
    
    surf_9way_info() : offset_left( 0 ), offset_right( 0 ), offset_top( 0 ), offset_bottom( 0 ),tile_flag(tile_flag_both),draw_center(true)
    {}
    surf_9way_info( int l, int t, surf_draw_image_flags f = tile_flag_both ) : offset_left( l ), offset_right( l ), offset_top( t ), offset_bottom( t ), tile_flag( f ),draw_center(true)
    {}
    surf_9way_info( int l, int t, int r, int b, surf_draw_image_flags f = tile_flag_both ) : offset_left( l ), offset_right( r ), offset_top( t ), offset_bottom( b ), tile_flag( f ),draw_center(true)
    {}
    surf_9way_info( int l, int t, int r, int b, surf_draw_image_flags f,bool dc ) : offset_left( l ), offset_right( r ), offset_top( t ), offset_bottom( b ), tile_flag( f ),draw_center(dc)
    {}
    surf_9way_info( const sqc::json::json_value& val );
    
    template <class U>
    surf_9way_info operator * ( U val ) const {
        return surf_9way_info( offset_left*val,offset_top*val,offset_right*val,offset_bottom*val,tile_flag,draw_center);
    }

	bool operator == (const surf_9way_info& _r)
	{
		return offset_bottom == _r.offset_bottom && offset_left == _r.offset_left &&
				offset_right == _r.offset_right && offset_top == _r.offset_top &&
				tile_flag == _r.tile_flag && draw_center == _r.draw_center;
	}

	bool operator != (const surf_9way_info& _r)
	{
		return !(*this == _r);
	}
};

enum surf_9way_source_type
{
    source_type_fully,
    source_type_left_half,
    source_type_right_half,
    source_type_left_right_half,
    source_type_top_half,
    source_type_bottom_half,
    source_type_top_bottom_half,
};


class surf_image_loader;
class surf_font_loader;

class surf_image;
typedef sstl::shared_ptr<surf_image> surf_image_ptr;

typedef std::list<surf_image_ptr> surf_image_list;
typedef std::vector<surf_image_ptr> surf_image_vector;

class surf_9way_image;
typedef sstl::shared_ptr<surf_9way_image> surf_9way_image_ptr;
class surf_rendertarget;
typedef sstl::shared_ptr<surf_rendertarget> surf_rendertarget_ptr;
class surf_billboard;
typedef sstl::shared_ptr<surf_billboard> surf_billboard_ptr;
typedef std::vector<surf_billboard_ptr> surf_billboard_vector;
typedef std::list<surf_billboard_ptr> surf_billboard_list;
class surf_material;
class surf_gradient_rect;
typedef sstl::shared_ptr<surf_gradient_rect> surf_gradient_rect_ptr;

enum surf_image_corner {
    surf_image_corner_top_left,
    surf_image_corner_bottom_left,
    surf_image_corner_top_right,
    surf_image_corner_bottom_right,
    surf_image_corners_amount
};

typedef sstl::array<surf_color,surf_image_corners_amount> surf_image_corners_color;
typedef sstl::array<surf_point,surf_image_corners_amount> surf_image_corners;
typedef std::vector<surf_color> surf_color_vector;
    
enum surf_compressed_texture_format {
    surf_compressed_texture_none,
    surf_compressed_texture_PVRTC_2,
    surf_compressed_texture_PVRTC_4,
    surf_compressed_texture_ETC1,
    surf_compressed_texture_PVRTC2_2,
    surf_compressed_texture_PVRTC2_4,
    surf_compressed_texture_ATC,
    surf_compressed_texture_ATC_interpolated,
    surf_compressed_texture_DXT1,
    surf_compressed_texture_DXT3,
    surf_compressed_texture_DXT5
};


enum surf_render_feature {
    surf_render_feature_alpha_test,
    surf_render_feature_binary_shader
};

enum surf_primitives_type {
    surf_primitives_type_triangles,
    surf_primitives_type_triangles_strip
};

enum surf_pixel_format {
    surf_pixel_format_unknown = -1,
    surf_pixel_format_rgba8,
    surf_pixel_format_rgba8_direct,
    surf_pixel_format_rgbx8,
    surf_pixel_format_rgb8,
    surf_pixel_format_rgba4,
    surf_pixel_format_rgb565,
    surf_pixel_format_a8
};
int get_format_bytes_per_pixel(surf_pixel_format fmt);
bool is_format_reduced(surf_pixel_format fmt);
bool is_format_have_alpha(surf_pixel_format fmt);

size_t get_compressed_size(surf_compressed_texture_format format, const surf_nsize& size,surf_pixel_format pixel_format);


extern const surf_color empty_color;
extern const surf_val empty_val;
extern const surf_point empty_point;
extern const surf_size empty_size;
extern const surf_string empty_string;

extern const int outline_font_width_space_reserve;
    
struct surf_image_point {
    surf::surf_point dst;
    surf::surf_point src;
    surf::surf_color color;
};
typedef std::vector<surf_image_point> surf_image_points;

enum surf_gl_image_filtering {
    surf_gl_image_filtering_nearest,
    surf_gl_image_filtering_linear,
    surf_gl_image_filtering_linear_mipmap_nearest,
    surf_gl_image_filtering_linear_mipmap_linear
};

struct surf_image_info;
typedef sstl::shared_ptr<surf_image_info> surf_image_info_ptr;


typedef struct zoom_data{
    zoom_data():min_zoom(.0),
          hard_min_zoom_ratio(1.0),
          max_zoom(.0),
          hard_max_zoom_ratio(1.0),
          def_zoom(.0){}
    
    bool configured(){
        return min_zoom || max_zoom || def_zoom;
    }
    surf_val min_zoom;
    surf_val hard_min_zoom_ratio;
    surf_val max_zoom;
    surf_val hard_max_zoom_ratio;
    surf_val def_zoom;
} zoom_data;


enum surf_render_api
{
    surf_render_api_opengl,
    surf_render_api_directx,
    surf_render_api_metal
};
END_NAMESPACE_SURF

#ifdef __GNUC__
#define SURF_DEPRECATED( description ) __attribute__((deprecated))
#else
#define SURF_DEPRECATED( description )
#endif

#if defined BUILD_PLATFORM_QT || defined SQ_CITY_TESTS
extern surf::surf_point surf_get_debug_point(const char* name);
extern void show_platform_message( const char* name);
#define DEBUG_CONTROLLER(XX) XX
#define DEBUG_MESSAGE(XX) show_platform_message(XX)
#else
#define DEBUG_CONTROLLER(XX) do{}while(false)
#define DEBUG_MESSAGE(XX)
#endif
    
NAMESPACE_SSTL


END_NAMESPACE_SSTL

SSTL_DECLARE_PRIMITIVE_TYPE(surf::surf_rect)
SSTL_DECLARE_PRIMITIVE_TYPE(surf::surf_size)
SSTL_DECLARE_PRIMITIVE_TYPE(surf::surf_color)
SSTL_DECLARE_PRIMITIVE_TYPE(surf::surf_point)
SSTL_DECLARE_PRIMITIVE_TYPE(surf::surf_dpoint)
SSTL_DECLARE_PRIMITIVE_TYPE(surf::surf_9way_info)

SSTL_DECLARE_ENUM(surf::surf_tile_flags)
    
SSTL_DECLARE_ENUM(surf::surf_draw_string_halign_type)
SSTL_DECLARE_ENUM(surf::surf_draw_string_valign_type)
SSTL_DECLARE_ENUM(surf::draw_string_truncation_type)
SSTL_DECLARE_ENUM(surf::draw_string_line_spacing_type)
SSTL_DECLARE_ENUM(surf::surf_brush_blend_)
SSTL_DECLARE_ENUM(surf::surf_9way_source_type)
SSTL_DECLARE_ENUM(surf::surf_blend_type)

#endif //__SURF_DEFS_H_INCLUDED

