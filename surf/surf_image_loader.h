#pragma once

#include "surf_image_info.h"

NAMESPACE_SURF

enum surf_image_file_type {
    surf_image_file_type_unknown,    ///< autodetect
    surf_image_file_type_png,
    surf_image_file_type_png4,
    surf_image_file_type_jpg,
    surf_image_file_type_sqimg,
    surf_image_file_type_sqf,
    surf_image_file_type_pvr,
    surf_image_file_type_etc,
    surf_image_file_type_atc,
    surf_image_file_type_dds
};

struct surf_create_image_info
{
    enum sqc_reading_path
    {
        from_bundle,
        from_temp
    };

    bool                    reduce_bitwidth     = false;
    surf_image_file_type    file_type           = surf_image_file_type_unknown;
    sqc_reading_path        reading_path        = from_bundle;
    bool                    premultiply_alpha   = true;
    int                     sprite_sheet_index  = 0;
    bool                    allow_npot          = true;
    bool                    cache               = false;

    //Info about who provides memory usage info.
    //If true, then graphics server provides it.
    //Otherwise caller shoud do it for statistics
    bool                    managed_by_graphics_server = true;
};

class surf_image_loader : public surf_object
{
public:
    surf_image_loader() : m_render_api(surf_render_api_opengl) {}

    void set_render_api( surf::surf_render_api api ) { m_render_api = api; }

    virtual void set_format_unsupported(surf_pixel_format fmt) = 0;
    virtual bool post_load_image(surf_image_info& image_info) const = 0;
    virtual bool load_image(const std::string& name, surf_image_info& image_info, const surf_create_image_info& create_info) const = 0;
    
    virtual bool load_source(const std::string& name, sstl::sstl_buffer& source) const = 0;
    
    virtual surf::surf_string copy_video(const surf::surf_string& name) const = 0;
    virtual bool remove_file(const surf::surf_string& name) const = 0;
protected:
    surf_render_api m_render_api;
};

END_NAMESPACE_SURF
