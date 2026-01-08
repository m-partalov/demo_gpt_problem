#ifndef SURF_9WAY_IMAGE_H_INCLUDED
#define SURF_9WAY_IMAGE_H_INCLUDED

#include "surf_defs.h"

NAMESPACE_SURF



class surf_9way_image {
public:
    
    surf_9way_image();
    bool create(const surf_string&, surf_9way_info const&, surf_graphics_server &);
    
    virtual void draw( surf_context_ptr ctx, surf_rect const &rect );
    virtual void draw( surf_context_ptr ctx, surf_rect const &rect, const surf_rect& gap );
    virtual void draw( surf_context_ptr ctx, surf_rect const &rect, surf_9way_source_type source_type );
    const surf_nsize get_corners_size() const;
    
	int get_offset_left() const;
	int get_offset_top() const;
	int get_offset_right() const;
	int get_offset_bottom() const;
    
	const surf_9way_info& get_info() const;
	void set_info(const surf_9way_info& nfo);

	void set_image_corners(surf_image_ptr _image);
	surf_image_ptr get_image_corners();

	surf_string get_name();
    
private:
    void draw_impl( surf_context_ptr ctx, const surf_9way_info& info, surf_rect const &rect, const surf_nrect& rect_from, const surf_rect& gap );
    surf_image_ptr  image_corners;
    surf_9way_info m_info;
};

typedef sstl::shared_ptr<surf_9way_image>   surf_9way_image_ptr;

END_NAMESPACE_SURF



#endif //SURF_9WAY_IMAGE_H_INCLUDED
