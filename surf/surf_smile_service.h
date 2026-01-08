#ifndef SURF_SMILE_SERVICE_H_
#define SURF_SMILE_SERVICE_H_

#include "surf_defs.h"

NAMESPACE_SURF

class surf_smile_service 
{
public:
    virtual ~surf_smile_service() {}

	virtual surf::surf_image_ptr render_code(surf::surf_graphics_server& graphics_server, const unsigned int* sequence, const int length, const surf::surf_val& font_size, surf::surf_point& corner) = 0;
    virtual void set_buffer(unsigned int key, const surf::surf_val& font_size, sstl::sstl_buffer_ptr buffer, const surf::surf_nsize& size, const surf::surf_point& corner) = 0;
};

typedef sstl::shared_ptr<surf_smile_service> surf_smile_service_ptr;

END_NAMESPACE_SURF

#endif
