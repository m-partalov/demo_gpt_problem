#pragma once


#include "surf_defs.h"
#include "surf_font_content.h"

NAMESPACE_SURF

class surf_font_loader : public surf_object
{
protected:
    virtual bool load_font_file( const char* name, sstl::sstl_buffer& data ) = 0;
public:
    surf_font_content_ptr load_font( const char *name );
    virtual surf_font_content_ptr load_bitmap_font( const surf_string& name, surf_graphics_server* graphics ) = 0;
};

END_NAMESPACE_SURF
