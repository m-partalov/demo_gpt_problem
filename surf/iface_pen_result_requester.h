#pragma once

#include "surf_defs.h"

NAMESPACE_SURF
class iface_pen_result_requester
{
public:
    virtual void clear_pen_result_requester() = 0;
    
    virtual int get_caret_position() const = 0;
    virtual void set_reduction_position(int reduction_position) = 0;
    
    virtual bool is_valid_current() const = 0;
    virtual const surf::surf_point& get_current_pen() const = 0;
    virtual void set_current_pen(const surf::surf_point& pen) = 0;

    virtual bool is_valid_last() const = 0;
    virtual const surf::surf_point& get_last_pen() const = 0;
    virtual void set_last_pen(const surf::surf_point& pen) = 0;
    
    virtual bool is_valid_first() const = 0;
    virtual const surf::surf_point& get_first_pen() const = 0;
    virtual void set_first_pen(const surf::surf_point& pen) = 0;
};
END_NAMESPACE_SURF
